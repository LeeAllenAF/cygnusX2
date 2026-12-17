#pragma once

#include "agent/Events.h"
#include "agent/Port.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Plain HTTP beside MCP: requests and responses as data, and the router that answers them. The router opens no socket, so
// tests run it in-process; Server.h carries it over the network.
namespace cygnus::agent {

struct Request
{
    std::string method, target, path, version = "HTTP/1.1";
    std::map<std::string, std::string> query;   // decoded
    std::map<std::string, std::string> headers; // names in lower case
    std::string body;

    bool has(std::string_view header) const;
    std::string header(std::string_view name) const; // empty when there is none
};

struct Response
{
    int status = 200;
    std::string contentType = "application/json";
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers;
    std::shared_ptr<Events::Follower> events; // when set, events follow the body until the client goes

    // For the log.
    std::string what; // the tool or MCP method
    std::string author;
    std::optional<Error> error;
};

// A request's first line and headers, up to the blank line. Refused when it is not HTTP/1.x.
std::optional<Error> readHead(std::string_view head, Request& request);

// The status line and headers of a response. It has a Content-Length, unless it streams events.
std::string responseHead(const Response& response, bool keepOpen);
std::string_view reasonPhrase(int status);

// An error as the body of a response: {"error": {"code", "message"}} with its status.
Response errorResponse(const Error& error);

class Mcp;

// Answers every request to the port: refuses what is not from this computer's own programs, sends /mcp to MCP and the
// rest to the port's actions, and logs each request.
class Router
{
public:
    explicit Router(Port& port);
    ~Router();
    Router(const Router&) = delete;
    Router& operator=(const Router&) = delete;

    Response handle(const Request& request);
    Port& port() { return port_; }

    // The text of `GET /`, made from the one description.
    std::string help(const std::string& address) const;

private:
    Response route(const Request& request);

    Port& port_;
    std::unique_ptr<Mcp> mcp_;
};

} // namespace cygnus::agent
