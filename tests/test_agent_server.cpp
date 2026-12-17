#include "agent_rig.h"

#include "agent/Server.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>

// The one test that opens a socket: on 127.0.0.1, at a port the system picks. It opens no audio device or MIDI port.
using namespace cygnus;
using namespace cygnus::agent;
using cygnus::testing::PortRig;

namespace {

// Reads until `until` has arrived, or two seconds pass.
std::string readUntil(juce::StreamingSocket& socket, std::string& buffer, const std::string& until)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds { 2 };
    while (buffer.find(until) == std::string::npos && std::chrono::steady_clock::now() < deadline)
    {
        if (socket.waitUntilReady(true, 100) != 1)
            continue;
        char chunk[4096];
        const auto got = socket.read(chunk, static_cast<int>(sizeof chunk), false);
        if (got <= 0)
            break;
        buffer.append(chunk, static_cast<std::size_t>(got));
    }
    return buffer;
}

// One whole response: its head, and a body as long as its Content-Length.
struct Answer
{
    std::string head, body;
};

Answer readResponse(juce::StreamingSocket& socket, std::string& buffer)
{
    readUntil(socket, buffer, "\r\n\r\n");
    const auto end = buffer.find("\r\n\r\n");
    REQUIRE(end != std::string::npos);
    Answer answer { buffer.substr(0, end), {} };
    buffer.erase(0, end + 4);
    const auto at = answer.head.find("Content-Length: ");
    REQUIRE(at != std::string::npos);
    const auto length = std::stoul(answer.head.substr(at + 16));
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds { 2 };
    while (buffer.size() < length && std::chrono::steady_clock::now() < deadline)
    {
        if (socket.waitUntilReady(true, 100) != 1)
            continue;
        char chunk[4096];
        const auto got = socket.read(chunk, static_cast<int>(sizeof chunk), false);
        if (got <= 0)
            break;
        buffer.append(chunk, static_cast<std::size_t>(got));
    }
    answer.body = buffer.substr(0, length);
    buffer.erase(0, std::min<std::size_t>(length, buffer.size()));
    return answer;
}

void send(juce::StreamingSocket& socket, const std::string& text)
{
    REQUIRE(socket.write(text.data(), static_cast<int>(text.size())) == static_cast<int>(text.size()));
}

} // namespace

TEST_CASE("The server answers real requests on 127.0.0.1, several on one connection", "[agent][server]")
{
    PortRig rig;
    Server server { rig.router };
    REQUIRE(server.start(0));
    REQUIRE(server.port() > 0);

    // A second server cannot take the same port: the app logs port_taken and goes on without one.
    {
        Server other { rig.router };
        CHECK_FALSE(other.start(server.port()));
    }

    juce::StreamingSocket socket;
    REQUIRE(socket.connect("127.0.0.1", server.port(), 2000));
    std::string buffer;

    send(socket, "GET /state HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(server.port()) + "\r\n\r\n");
    auto answer = readResponse(socket, buffer);
    CHECK(answer.head.starts_with("HTTP/1.1 200 OK"));
    CHECK(answer.head.find("Content-Type: application/json") != std::string::npos);
    CHECK(static_cast<int>(PortRig::json({ 200, {}, answer.body })["revision"]) == 0);

    // The same connection again, with a body that waits for 100 Continue.
    const std::string body = R"({"operations": [{"op": "add-bus", "name": "Wire"}], "author": "tester"})";
    send(socket, "POST /apply HTTP/1.1\r\nHost: localhost\r\nContent-Type: application/json\r\nExpect: 100-continue\r\nContent-Length: "
                     + std::to_string(body.size()) + "\r\n\r\n");
    readUntil(socket, buffer, "100 Continue\r\n\r\n");
    REQUIRE(buffer.starts_with("HTTP/1.1 100 Continue\r\n\r\n"));
    buffer.erase(0, buffer.find("\r\n\r\n") + 4);
    send(socket, body);
    answer = readResponse(socket, buffer);
    CHECK(answer.head.starts_with("HTTP/1.1 200 OK"));
    CHECK(static_cast<int>(PortRig::json({ 200, {}, answer.body })["revision"]) == 1);
    CHECK(rig.rig.project.busses.size() == 2);

    // A page in a browser is turned away.
    send(socket, "GET /state HTTP/1.1\r\nHost: 127.0.0.1\r\nOrigin: https://example.com\r\nConnection: close\r\n\r\n");
    answer = readResponse(socket, buffer);
    CHECK(answer.head.starts_with("HTTP/1.1 403"));

    server.stop();
    CHECK(server.connections() == 0);
}

TEST_CASE("Events stream over a real connection as changes happen", "[agent][server][events]")
{
    PortRig rig;
    Server server { rig.router };
    REQUIRE(server.start(0));

    juce::StreamingSocket socket;
    REQUIRE(socket.connect("127.0.0.1", server.port(), 2000));
    std::string buffer;
    send(socket, "GET /events HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n");
    readUntil(socket, buffer, "event: ready");
    CHECK(buffer.starts_with("HTTP/1.1 200 OK"));
    CHECK(buffer.find("Content-Type: text/event-stream") != std::string::npos);
    CHECK(buffer.find("Content-Length") == std::string::npos);

    // A change made in-process, as the window would make one.
    REQUIRE(rig.rig.changes.apply({ AddBus { 0, -1, "Late" } }, Author::person(), "Add bus").ok);
    readUntil(socket, buffer, "\"label\":");
    CHECK(buffer.find("event: change\nid: 1\ndata: {") != std::string::npos);
    CHECK(buffer.find("Add bus") != std::string::npos);

    socket.close();
    server.stop();
}
