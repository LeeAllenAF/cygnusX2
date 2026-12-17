#include "agent/Http.h"

#include "agent/Json.h"
#include "agent/Mcp.h"
#include "core/Log.h"
#include "engine/Grid.h"
#include "engine/Instrument.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>

namespace cygnus::agent {

namespace {

using json::Object;
using json::text;

std::string lower(std::string_view from)
{
    std::string out { from };
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

std::string trim(std::string_view from)
{
    const auto first = from.find_first_not_of(" \t");
    if (first == std::string_view::npos)
        return {};
    return std::string { from.substr(first, from.find_last_not_of(" \t") - first + 1) };
}

std::string decode(std::string_view from)
{
    std::string out;
    for (std::size_t i = 0; i < from.size(); ++i)
    {
        if (from[i] == '+')
            out += ' ';
        else if (from[i] == '%' && i + 2 < from.size() && std::isxdigit(static_cast<unsigned char>(from[i + 1])) && std::isxdigit(static_cast<unsigned char>(from[i + 2])))
        {
            out += static_cast<char>(std::stoi(std::string { from.substr(i + 1, 2) }, nullptr, 16));
            i += 2;
        }
        else
            out += from[i];
    }
    return out;
}

// Only this computer's own programs: a browser's page sends an Origin, and a page that tricks the browser into calling
// 127.0.0.1 through its own name (DNS rebinding) sends that name as the Host.
std::optional<std::string> whyRefused(const Request& request)
{
    if (request.has("origin"))
        return "origin";
    auto host = lower(request.header("host"));
    if (const auto colon = host.find(':'); colon != std::string::npos)
    {
        const auto port = host.substr(colon + 1);
        if (port.empty() || !std::all_of(port.begin(), port.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
            return "host";
        host = host.substr(0, colon);
    }
    if (host != "127.0.0.1" && host != "localhost")
        return "host";
    return std::nullopt;
}

Response jsonResponse(const juce::var& value)
{
    Response response;
    response.body = json::line(value);
    return response;
}

Response fromReply(const Reply& reply)
{
    auto response = reply.error ? errorResponse(*reply.error) : jsonResponse(reply.value);
    response.author = reply.author;
    return response;
}

std::string shortened(std::string text, std::size_t most = 120)
{
    if (text.size() > most)
        text = text.substr(0, most) + "...";
    return text;
}

} // namespace

bool Request::has(std::string_view name) const
{
    return headers.contains(lower(name));
}

std::string Request::header(std::string_view name) const
{
    const auto found = headers.find(lower(name));
    return found == headers.end() ? std::string {} : found->second;
}

std::optional<Error> readHead(std::string_view head, Request& request)
{
    const auto bad = [](std::string message) { return Error { "bad-request", std::move(message) }; };
    const auto firstEnd = head.find("\r\n");
    const auto first = head.substr(0, firstEnd);
    const auto space1 = first.find(' ');
    const auto space2 = first.find(' ', space1 == std::string_view::npos ? space1 : space1 + 1);
    if (space1 == std::string_view::npos || space2 == std::string_view::npos)
        return bad("The request's first line is not \"METHOD /path HTTP/1.1\".");
    request.method = std::string { first.substr(0, space1) };
    request.target = std::string { first.substr(space1 + 1, space2 - space1 - 1) };
    request.version = std::string { first.substr(space2 + 1) };
    if (!request.version.starts_with("HTTP/1.") || request.target.empty() || request.target[0] != '/')
        return bad("Only HTTP/1.x requests for a path are answered.");

    const auto question = request.target.find('?');
    request.path = decode(std::string_view { request.target }.substr(0, question));
    if (question != std::string::npos)
    {
        std::string_view rest { request.target };
        rest.remove_prefix(question + 1);
        while (!rest.empty())
        {
            const auto amp = rest.find('&');
            const auto pair = rest.substr(0, amp);
            const auto equals = pair.find('=');
            request.query[decode(pair.substr(0, equals))] = equals == std::string_view::npos ? std::string {} : decode(pair.substr(equals + 1));
            rest = amp == std::string_view::npos ? std::string_view {} : rest.substr(amp + 1);
        }
    }

    std::string_view lines = firstEnd == std::string_view::npos ? std::string_view {} : head.substr(firstEnd + 2);
    while (!lines.empty())
    {
        const auto end = lines.find("\r\n");
        const auto line = lines.substr(0, end);
        lines = end == std::string_view::npos ? std::string_view {} : lines.substr(end + 2);
        if (line.empty())
            continue;
        const auto colon = line.find(':');
        if (colon == std::string_view::npos || colon == 0)
            return bad("A header line has no name.");
        request.headers[lower(trim(line.substr(0, colon)))] = trim(line.substr(colon + 1));
    }
    return std::nullopt;
}

std::string_view reasonPhrase(int status)
{
    switch (status)
    {
        case 100: return "Continue";
        case 200: return "OK";
        case 202: return "Accepted";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 406: return "Not Acceptable";
        case 409: return "Conflict";
        case 410: return "Gone";
        case 411: return "Length Required";
        case 413: return "Content Too Large";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default: return "Status";
    }
}

std::string responseHead(const Response& response, bool keepOpen)
{
    std::string head = "HTTP/1.1 " + std::to_string(response.status) + " " + std::string { reasonPhrase(response.status) } + "\r\n";
    if (!response.contentType.empty() && (!response.body.empty() || response.events))
        head += "Content-Type: " + response.contentType + "\r\n";
    if (response.events)
        head += "Cache-Control: no-store\r\nX-Accel-Buffering: no\r\nConnection: close\r\n";
    else
    {
        head += "Content-Length: " + std::to_string(response.body.size()) + "\r\nCache-Control: no-store\r\n";
        head += keepOpen ? "Connection: keep-alive\r\n" : "Connection: close\r\n";
    }
    for (const auto& [name, value] : response.headers)
        head += name + ": " + value + "\r\n";
    return head + "\r\n";
}

Response errorResponse(const Error& error)
{
    Response response;
    response.status = statusFor(error);
    response.body = json::line(Object().set("error", Object().set("code", text(error.code)).set("message", text(error.message))));
    response.error = error;
    return response;
}

Router::Router(Port& port) : port_(port), mcp_(std::make_unique<Mcp>(port)) {}

Router::~Router() = default;

Response Router::handle(const Request& request)
{
    const auto started = std::chrono::steady_clock::now();
    Response response;
    if (const auto reason = whyRefused(request))
    {
        response = errorResponse({ "forbidden", "The port answers only programs on this computer: no Origin header, and a Host of 127.0.0.1 or localhost." });
        log::warn("port", "refused",
                  { { "reason", *reason }, { "value", shortened(request.header(*reason == "origin" ? "origin" : "host")) }, { "path", request.path } });
    }
    else
        response = route(request);

    const auto milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    std::vector<log::Field> fields { { "method", request.method },
                                     { "path", request.path },
                                     { "status", static_cast<std::int64_t>(response.status) },
                                     { "ms", std::round(milliseconds * 10.0) / 10.0 } };
    if (!response.what.empty())
        fields.push_back({ "what", response.what });
    if (!response.author.empty())
        fields.push_back({ "author", response.author });
    if (response.error)
    {
        fields.push_back({ "code", response.error->code });
        fields.push_back({ "message", shortened(response.error->message, 300) });
        log::warn("port", "request", std::move(fields));
    }
    else
        log::debug("port", "request", std::move(fields));
    return response;
}

Response Router::route(const Request& request)
{
    if (request.path == "/mcp")
    {
        if (request.method == "POST")
            return mcp_->handle(request);
        auto response = errorResponse({ "wrong-method", "MCP takes POST here. There is no stream to GET: follow events at GET /events." });
        response.headers.push_back({ "Allow", "POST" });
        return response;
    }

    if (request.path == "/" || request.path == "/events")
    {
        if (request.method != "GET")
        {
            auto response = errorResponse({ "wrong-method", request.path + " takes GET." });
            response.headers.push_back({ "Allow", "GET" });
            return response;
        }
        if (request.path == "/")
        {
            Response response;
            response.contentType = "text/plain; charset=utf-8";
            response.body = help(request.header("host").empty() ? "127.0.0.1:5865" : request.header("host"));
            return response;
        }
        // Changes since a revision, if asked for; a browser's EventSource asks with Last-Event-ID when it reconnects.
        std::optional<std::uint64_t> since;
        const auto written = request.query.contains("since") ? request.query.at("since") : request.header("last-event-id");
        if (!written.empty())
        {
            if (!std::all_of(written.begin(), written.end(), [](unsigned char c) { return std::isdigit(c) != 0; }) || written.size() > 18)
                return errorResponse({ "bad-value", "\"since\" is a revision: a whole number." });
            since = std::stoull(written);
        }
        auto followed = port_.events().follow(since);
        if (auto* problem = std::get_if<Error>(&followed))
            return errorResponse(*problem);
        Response response;
        response.contentType = "text/event-stream";
        response.body = ": CygnusX2 events. \"change\" for each step of history, its revision the id; \"transport\" as it moves.\nretry: 2000\n\n";
        response.events = std::get<std::shared_ptr<Events::Follower>>(followed);
        response.what = "events";
        return response;
    }

    const auto* action = port_.atPath(request.path);
    if (action == nullptr)
        return errorResponse({ "unknown-path", "There is nothing at " + request.path + ". GET / lists every request." });
    if (request.method != action->method)
    {
        auto response = errorResponse({ "wrong-method", request.path + " takes " + action->method + "." });
        response.headers.push_back({ "Allow", action->method });
        return response;
    }

    juce::var arguments(new juce::DynamicObject());
    if (request.method == "POST" && request.body.find_first_not_of(" \t\r\n") != std::string::npos)
    {
        std::string problem;
        const auto parsed = json::parse(request.body, problem);
        if (!parsed || !parsed->isObject() || parsed->isArray())
            return errorResponse({ "bad-request", "The body should be a JSON object" + (problem.empty() ? std::string { "." } : ": " + problem) });
        arguments = *parsed;
    }
    else if (request.method == "GET" && !request.query.empty())
        return errorResponse({ "unknown-key", request.path + " takes no query." });

    auto response = fromReply(port_.run(*action, arguments));
    response.what = action->tool.empty() ? action->path : action->tool;
    return response;
}

std::string Router::help(const std::string& address) const
{
    std::string out = "CygnusX2 agent port, " + port_.version() + ", " + port_.options().mode
                      + ". It answers only programs on this computer, and everything stays on it.\n\n";
    out += "MCP: POST /mcp, JSON-RPC 2.0 over Streamable HTTP, with the same actions as tools. For Claude Code:\n";
    out += "  claude mcp add --transport http cygnusx2 http://" + address + "/mcp\n\n";
    out += "Plain HTTP: bodies and answers are JSON, and unknown keys are refused. A refusal is\n"
           "{\"error\": {\"code\": \"...\", \"message\": \"...\"}} with a fitting status. Name yourself with \"author\": your changes are\n"
           "then yours to take back. Ids such as track:3 never change. Positions and lengths are ticks, 960 a quarter note.\n\n";
    out += "GET  /             this help\n";
    out += "GET  /events       server-sent events: \"change\" for each step of history (its revision is the event's id) and\n"
           "                   \"transport\" when it starts, stops or moves a beat. ?since=<revision> first sends the changes\n"
           "                   after it, from the last " + std::to_string(Events::kept) + "; answered 410 cannot-replay when they are gone.\n";
    for (const auto& action : port_.actions())
    {
        if (action.path.empty())
            continue;
        auto line = action.method + std::string(5 - std::min<std::size_t>(action.method.size(), 4), ' ') + action.path;
        line += std::string(line.size() < 19 ? 19 - line.size() : 1, ' ');
        out += line + action.about + (action.tool.empty() ? "" : " (MCP: " + action.tool + ")") + "\n";
        out += helpLines(action.input, "    ");
    }
    out += "MCP alone: begin_turn {label, author} and end_turn {author}, as POST /turn.\n\n";

    out += "Operations, for apply. describe gives them as JSON.\n";
    for (const auto& operation : operationSchemas())
    {
        out += "  " + operation.name + "  " + operation.about + "\n";
        out += helpLines(operation.shape, "      ");
        std::string ignored;
        const auto example = json::parse(operation.example, ignored);
        out += "      e.g. " + (example ? json::line(*example) : operation.example) + "\n";
    }
    out += "\nProperties set can change:\n";
    for (const auto& rule : propertyRules())
        out += "  " + std::string { nameOf(rule.kind) } + " " + std::string { rule.name } + " (" + std::string { rule.type } + ")  " + std::string { rule.about } + "\n";

    const auto joined = [](const auto& words) {
        std::string text;
        for (const auto& word : words)
            text += (text.empty() ? "" : ", ") + std::string { word };
        return text;
    };
    std::vector<std::string_view> scaleIds;
    for (const auto& scale : scales())
        scaleIds.push_back(scale.id);
    out += "\nInstruments: " + joined(engine::instrumentIds()) + "\n";
    out += "Grid blocks: " + joined(engine::blockKinds()) + "\n";
    out += "Scales: " + joined(scaleIds) + "\n";
    out += "Error codes: " + joined(errorCodes()) + "\n";
    return out;
}

} // namespace cygnus::agent
