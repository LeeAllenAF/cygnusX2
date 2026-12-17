#include "agent/Server.h"

#include "core/Log.h"

#include <algorithm>
#include <cctype>
#include <chrono>

namespace cygnus::agent {

namespace {

using Clock = std::chrono::steady_clock;

constexpr int sliceMs = 250;                       // how often a waiting connection looks to see if the server stops
constexpr auto requestTime = std::chrono::seconds { 10 }; // a request that has begun must arrive whole within this
constexpr auto keepAlive = std::chrono::seconds { 15 };   // a quiet event stream sends a comment this often

std::string lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// Sends all of it. The socket does not block once read from, so a full send buffer means waiting until it can take more.
bool sendAll(juce::StreamingSocket& socket, std::string_view data)
{
    const auto until = Clock::now() + requestTime;
    while (!data.empty())
    {
        const auto sent = socket.write(data.data(), static_cast<int>(std::min<std::size_t>(data.size(), 1 << 20)));
        if (sent > 0)
        {
            data.remove_prefix(static_cast<std::size_t>(sent));
            continue;
        }
        if (Clock::now() > until || socket.waitUntilReady(false, sliceMs) < 0)
            return false;
    }
    return true;
}

// Reads what has arrived, waiting up to a slice for it. Less than 0 when the connection is gone.
int readSome(juce::StreamingSocket& socket, std::string& into)
{
    const auto ready = socket.waitUntilReady(true, sliceMs);
    if (ready <= 0)
        return ready;
    char chunk[16384];
    const auto got = socket.read(chunk, static_cast<int>(sizeof chunk), false);
    if (got <= 0)
        return -1; // ready to read but nothing there: the other end closed
    into.append(chunk, static_cast<std::size_t>(got));
    return got;
}

} // namespace

Server::Server(Router& router) : router_(router) {}

Server::~Server()
{
    stop();
}

bool Server::start(int port)
{
    listener_ = std::make_unique<juce::StreamingSocket>();
    if (!listener_->createListener(port, "127.0.0.1"))
    {
        listener_.reset();
        return false;
    }
    port_ = listener_->getBoundPort();
    stopping_.store(false);
    acceptor_ = std::thread([this] { acceptLoop(); });
    return true;
}

void Server::stop()
{
    if (stopping_.exchange(true) || listener_ == nullptr)
        return;
    listener_->close(); // wakes the thread waiting for a connection
    if (acceptor_.joinable())
        acceptor_.join();
    reap(true);
    listener_.reset();
}

int Server::connections() const
{
    const std::scoped_lock guard { lock_ };
    return static_cast<int>(std::count_if(connections_.begin(), connections_.end(), [](const Connection& c) { return !c.done->load(); }));
}

void Server::reap(bool all)
{
    std::vector<Connection> finished;
    {
        const std::scoped_lock guard { lock_ };
        for (auto it = connections_.begin(); it != connections_.end();)
            if (all || it->done->load())
            {
                finished.push_back(std::move(*it));
                it = connections_.erase(it);
            }
            else
                ++it;
    }
    for (auto& connection : finished)
        if (connection.thread.joinable())
            connection.thread.join();
}

void Server::acceptLoop()
{
    while (!stopping_.load())
    {
        std::unique_ptr<juce::StreamingSocket> client { listener_->waitForNextConnection() };
        if (client == nullptr)
        {
            if (!stopping_.load())
                std::this_thread::sleep_for(std::chrono::milliseconds { 20 });
            continue;
        }
        reap(false);
        if (connections() >= maxConnections)
        {
            const auto response = errorResponse({ "busy", "The port has " + std::to_string(maxConnections) + " connections open. Close one, or try again." });
            sendAll(*client, responseHead(response, false) + response.body);
            log::warn("port", "too_many_connections", { { "connections", static_cast<std::int64_t>(maxConnections) } });
            continue;
        }
        auto done = std::make_shared<std::atomic<bool>>(false);
        const std::scoped_lock guard { lock_ };
        connections_.push_back({ std::thread([this, socket = std::move(client), done] {
                                     serve(*socket);
                                     socket->close();
                                     done->store(true);
                                 }),
                                 done });
    }
}

void Server::serve(juce::StreamingSocket& socket)
{
    std::string buffer;
    auto quietSince = Clock::now();
    while (!stopping_.load())
    {
        // The head, up to its blank line.
        std::size_t headEnd = std::string::npos;
        while ((headEnd = buffer.find("\r\n\r\n")) == std::string::npos)
        {
            if (buffer.size() > maxHead)
            {
                const auto response = errorResponse({ "too-large", "The request's head is larger than 32 KB." });
                sendAll(socket, responseHead(response, false) + response.body);
                return;
            }
            const auto got = readSome(socket, buffer);
            if (got < 0 || stopping_.load())
                return;
            if (got > 0)
                quietSince = Clock::now();
            else if (Clock::now() - quietSince > (buffer.empty() ? std::chrono::seconds { idleSeconds } : requestTime))
                return;
        }
        Request request;
        const auto problem = readHead(std::string_view { buffer }.substr(0, headEnd), request);
        buffer.erase(0, headEnd + 4);
        const auto refuse = [&](const Error& error) {
            const auto response = errorResponse(error);
            sendAll(socket, responseHead(response, false) + response.body);
        };
        if (problem)
            return refuse(*problem);

        // The body, as long as Content-Length says.
        if (request.has("transfer-encoding"))
            return refuse({ "bad-request", "Send the body with a Content-Length: chunked bodies are not read." });
        std::size_t length = 0;
        if (const auto written = request.header("content-length"); !written.empty())
        {
            if (written.size() > 12 || !std::all_of(written.begin(), written.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
                return refuse({ "bad-request", "Content-Length is not a number." });
            length = static_cast<std::size_t>(std::stoull(written));
        }
        if (length > maxBody)
            return refuse({ "too-large", "A body may be up to 8 MB." });
        if (lower(request.header("expect")) == "100-continue" && buffer.size() < length)
            if (!sendAll(socket, "HTTP/1.1 100 Continue\r\n\r\n"))
                return;
        const auto started = Clock::now();
        while (buffer.size() < length)
        {
            const auto got = readSome(socket, buffer);
            if (got < 0 || stopping_.load() || Clock::now() - started > requestTime)
                return;
        }
        request.body = buffer.substr(0, length);
        buffer.erase(0, length);

        const auto connection = lower(request.header("connection"));
        const auto keepOpen = request.version == "HTTP/1.1" ? connection != "close" : connection == "keep-alive";
        const auto response = router_.handle(request);
        if (response.events)
            return streamEvents(socket, response);
        if (!sendAll(socket, responseHead(response, keepOpen) + response.body) || !keepOpen)
            return;
        quietSince = Clock::now();
    }
}

void Server::streamEvents(juce::StreamingSocket& socket, const Response& response)
{
    const auto opened = Clock::now();
    auto lastSent = opened;
    std::int64_t sent = 0;
    std::string reason = "client closed";
    if (!sendAll(socket, responseHead(response, false) + response.body))
        return;
    while (true)
    {
        if (stopping_.load())
        {
            reason = "port stopped";
            break;
        }
        if (const auto event = response.events->next(std::chrono::milliseconds { sliceMs }))
        {
            if (!sendAll(socket, sseText(*event)))
                break;
            ++sent;
            lastSent = Clock::now();
            continue;
        }
        if (response.events->lost())
        {
            sendAll(socket, "event: lost\ndata: {\"reason\":\"The client fell too far behind. Read the state and follow again.\"}\n\n");
            reason = "fell behind";
            break;
        }
        if (response.events->closed())
        {
            reason = "port stopped";
            break;
        }
        // Whether the client has gone: readable with nothing to read means closed.
        if (socket.waitUntilReady(true, 0) != 0)
        {
            char discard[256];
            if (socket.read(discard, static_cast<int>(sizeof discard), false) <= 0)
                break;
        }
        if (Clock::now() - lastSent > keepAlive)
        {
            if (!sendAll(socket, ": still here\n\n"))
                break;
            lastSent = Clock::now();
        }
    }
    log::debug("port", "events_closed",
               { { "events", sent }, { "seconds", std::chrono::duration<double>(Clock::now() - opened).count() }, { "reason", reason } });
}

} // namespace cygnus::agent
