#include "agent/Mcp.h"

#include "agent/Json.h"

#include <algorithm>

namespace cygnus::agent {

namespace {

using json::Object;
using json::text;

constexpr const char* metaVersion = "io.modelcontextprotocol/protocolVersion";
constexpr const char* metaCapabilities = "io.modelcontextprotocol/clientCapabilities";
constexpr const char* metaServerInfo = "io.modelcontextprotocol/serverInfo";

// JSON-RPC's codes, and MCP's own.
constexpr int parseError = -32700;
constexpr int invalidRequest = -32600;
constexpr int methodNotFound = -32601;
constexpr int invalidParams = -32602;
constexpr int headerMismatch = -32020;
constexpr int unsupportedVersion = -32022;

bool knownVersion(std::string_view version, bool modernOnes)
{
    const auto& all = Mcp::versions();
    return std::any_of(all.begin(), all.end(), [&](std::string_view known) { return known == version && (known == Mcp::modern) == modernOnes; });
}

juce::var versionList(bool modernOnly)
{
    juce::Array<juce::var> list;
    for (const auto version : Mcp::versions())
        if (!modernOnly || version == Mcp::modern)
            list.add(text(version));
    return list;
}

// A JSON-RPC answer that is an error, with what the log needs.
Response failure(int status, const juce::var& id, int code, const std::string& message, const juce::var& data = {})
{
    Object error;
    error.set("code", code).set("message", text(message));
    if (!data.isVoid())
        error.set("data", data);
    Response response;
    response.status = status;
    response.body = json::line(Object().set("jsonrpc", "2.0").set("id", id).set("error", error));
    response.error = Error { "mcp " + std::to_string(code), message };
    return response;
}

// "=?base64?...?=" in a header stands for text that is not plain ASCII.
std::string headerText(const std::string& value)
{
    if (!value.starts_with("=?base64?") || !value.ends_with("?=") || value.size() < 11)
        return value;
    juce::MemoryOutputStream decoded;
    if (!juce::Base64::convertFromBase64(decoded, json::text(std::string_view { value }.substr(9, value.size() - 11))))
        return value;
    return decoded.toString().toStdString();
}

juce::var serverInfo(const Port& port)
{
    return Object().set("name", "CygnusX2").set("title", "CygnusX2").set("version", text(port.version()));
}

juce::var capabilities()
{
    return Object().set("tools", Object().set("listChanged", false));
}

} // namespace

const std::vector<std::string_view>& Mcp::versions()
{
    static const std::vector<std::string_view> all { modern, latestLegacy, "2025-06-18", "2025-03-26" };
    return all;
}

std::string_view Mcp::instructions()
{
    return "CygnusX2 is a music workstation running on this computer. Read get_state first: the project as JSON, its revision, and "
           "the transport. Everything in it has an id such as track:3 that never changes. Change the project only with apply: typed "
           "operations, applied all together or refused with an error code; describe lists each with its fields and an example. "
           "Name yourself with \"author\", so take_back can undo your own last step or turn without touching the person's work. "
           "Positions and lengths are ticks, 960 a quarter note. listen renders offline and answers in numbers; transport and "
           "play_notes sound through the person's speakers when the app runs with its devices.";
}

Mcp::Mcp(Port& port) : port_(port) {}

juce::var Mcp::tools() const
{
    juce::Array<juce::var> list;
    for (const auto& action : port_.actions())
    {
        if (action.tool.empty())
            continue;
        const auto annotations = Object()
                                     .set("title", text(action.title))
                                     .set("readOnlyHint", action.readOnly)
                                     .set("destructiveHint", action.destructive)
                                     .set("openWorldHint", false);
        list.add(Object()
                     .set("name", text(action.tool))
                     .set("title", text(action.title))
                     .set("description", text(action.about))
                     .set("inputSchema", jsonSchema(action.input))
                     .set("annotations", annotations));
    }
    return list;
}

Response Mcp::handle(const Request& request)
{
    std::string problem;
    const auto parsed = json::parse(request.body, problem);
    if (!parsed)
        return failure(400, {}, parseError, "The body is not JSON: " + problem);
    const auto& message = *parsed;
    if (message.isArray())
        return failure(400, {}, invalidRequest, "Batches are not answered: send one message a request.");
    const auto* object = message.getDynamicObject();
    if (object == nullptr || message["jsonrpc"].toString() != "2.0")
        return failure(400, {}, invalidRequest, "A message is a JSON-RPC 2.0 object, with \"jsonrpc\": \"2.0\".");

    Response accepted;
    accepted.status = 202;
    if (!message["method"].isString())
    {
        // A response to a request the server never sent: nothing to do.
        if (object->hasProperty("result") || object->hasProperty("error"))
            return accepted;
        return failure(400, message["id"], invalidRequest, "A request needs a \"method\".");
    }
    const auto method = json::str(message["method"]);
    accepted.what = method;
    if (!object->hasProperty("id"))
        return accepted; // a notification, such as notifications/initialized
    const auto& id = message["id"];
    if (!(id.isString() || id.isInt() || id.isInt64()))
        return failure(400, {}, invalidRequest, "A request's id is text or a whole number, and never null.");
    const auto& params = message["params"];
    if (!params.isVoid() && !params.isObject())
        return failure(400, id, invalidParams, "\"params\" is an object.");

    // The era: a modern request carries its version in _meta; `initialize` opens a legacy one.
    const auto& meta = params["_meta"];
    const auto perRequest = method != "initialize" && !meta[metaVersion].isVoid();
    const auto header = request.header("mcp-protocol-version");
    if (perRequest)
    {
        const auto version = json::str(meta[metaVersion]);
        if (header != version)
            return failure(400, id, headerMismatch, "The MCP-Protocol-Version header (\"" + header + "\") does not match the request's version (\"" + version + "\").");
        if (!knownVersion(version, true))
            return failure(400, id, unsupportedVersion, "Unsupported protocol version",
                           Object().set("supported", versionList(true)).set("requested", text(version)));
        if (request.header("mcp-method") != method)
            return failure(400, id, headerMismatch, "The Mcp-Method header does not match the method \"" + method + "\".");
        if (method == "tools/call" && headerText(request.header("mcp-name")) != json::str(params["name"]))
            return failure(400, id, headerMismatch, "The Mcp-Name header does not match the tool's name.");
        if (meta[metaCapabilities].isVoid())
            return failure(400, id, invalidParams, std::string { "_meta needs " } + metaCapabilities + ".");
    }
    else if (!header.empty() && method != "initialize" && !knownVersion(header, false))
    {
        if (header == Mcp::modern)
            return failure(400, id, invalidParams, "A request of protocol version " + std::string { Mcp::modern } + " carries its version and capabilities in params._meta.");
        return failure(400, id, unsupportedVersion, "Unsupported protocol version", Object().set("supported", versionList(false)).set("requested", text(header)));
    }

    juce::var result;
    Response response;
    response.what = method;
    if (method == "initialize")
    {
        const auto asked = json::str(params["protocolVersion"]);
        const auto chosen = knownVersion(asked, false) ? asked : std::string { latestLegacy };
        result = Object()
                     .set("protocolVersion", text(chosen))
                     .set("capabilities", capabilities())
                     .set("serverInfo", serverInfo(port_))
                     .set("instructions", text(instructions()));
    }
    else if (method == "server/discover")
        result = Object().set("supportedVersions", versionList(false)).set("capabilities", capabilities()).set("instructions", text(instructions()));
    else if (method == "ping")
        result = Object();
    else if (method == "tools/list")
        result = Object().set("tools", tools());
    else if (method == "tools/call")
    {
        const auto& name = params["name"];
        const auto* action = name.isString() ? port_.tool(json::str(name)) : nullptr;
        if (action == nullptr)
            return failure(200, id, invalidParams, "Unknown tool: " + json::str(name) + ". tools/list names them.");
        const auto& arguments = params["arguments"];
        if (!arguments.isVoid() && (!arguments.isObject() || arguments.isArray()))
            return failure(200, id, invalidParams, "\"arguments\" is an object.");
        const auto reply = port_.run(*action, arguments);
        const auto answer = reply.error ? json::line(Object().set("error", Object().set("code", text(reply.error->code)).set("message", text(reply.error->message))))
                                        : json::line(reply.value);
        result = Object()
                     .set("content", juce::Array<juce::var> { Object().set("type", "text").set("text", text(answer)) })
                     .set("isError", reply.error.has_value());
        response.what = "tools/call " + action->tool;
        response.author = reply.author;
        response.error = reply.error;
    }
    else
        return failure(perRequest ? 404 : 200, id, methodNotFound, "There is no method " + method + " here.");

    if (perRequest)
    {
        result.getDynamicObject()->setProperty("resultType", "complete");
        result.getDynamicObject()->setProperty("_meta", Object().set(metaServerInfo, serverInfo(port_)));
    }
    response.body = json::line(Object().set("jsonrpc", "2.0").set("id", id).set("result", result));
    return response;
}

} // namespace cygnus::agent
