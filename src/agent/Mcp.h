#pragma once

#include "agent/Http.h"

#include <string_view>
#include <vector>

// MCP over Streamable HTTP at POST /mcp: JSON-RPC 2.0, answered with application/json. The port's actions are its tools.
//
// It speaks both eras of the protocol (decided 2026-12-17, from the specification of 2026-07-28):
// - modern (2026-07-28): no handshake; every request carries its version and the client's capabilities in params._meta,
//   mirrored in the MCP-Protocol-Version, Mcp-Method and Mcp-Name headers;
// - legacy (2025-11-25 and earlier): an `initialize` handshake first. No session is kept, which the legacy protocol allows.
namespace cygnus::agent {

class Mcp
{
public:
    // Newest first. The first is the modern one.
    static const std::vector<std::string_view>& versions();
    static constexpr std::string_view modern = "2026-07-28";
    static constexpr std::string_view latestLegacy = "2025-11-25";

    explicit Mcp(Port& port);

    // One POST to /mcp.
    Response handle(const Request& request);

    // The tools, as tools/list gives them: made from the port's actions.
    juce::var tools() const;

    // What the server says about itself to a client that asks.
    static std::string_view instructions();

private:
    Port& port_;
};

} // namespace cygnus::agent
