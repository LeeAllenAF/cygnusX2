#include "agent_rig.h"

#include "agent/Mcp.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;
using namespace cygnus::agent;
using cygnus::testing::code;
using cygnus::testing::LogWatch;
using cygnus::testing::PortRig;

namespace {

juce::var body(const Response& response)
{
    return PortRig::json(response);
}

std::string str(const juce::var& value)
{
    return value.toString().toStdString();
}

const std::map<std::string, std::string> modernHeaders(const std::string& method, const std::string& name = {})
{
    std::map<std::string, std::string> headers { { "mcp-protocol-version", "2026-07-28" }, { "mcp-method", method } };
    if (!name.empty())
        headers["mcp-name"] = name;
    return headers;
}

std::string modernMeta()
{
    return R"("_meta": {"io.modelcontextprotocol/protocolVersion": "2026-07-28", "io.modelcontextprotocol/clientCapabilities": {}})";
}

} // namespace

TEST_CASE("GET / is help made from the one description", "[agent][http]")
{
    PortRig rig;
    const auto response = rig.send("GET", "/", {}, { { "host", "localhost:5866" } });
    CHECK(response.status == 200);
    CHECK(response.contentType.starts_with("text/plain"));
    CHECK(response.body.find("POST /apply") != std::string::npos);
    CHECK(response.body.find("split-region") != std::string::npos);
    CHECK(response.body.find("claude mcp add --transport http cygnusx2 http://localhost:5866/mcp") != std::string::npos);
}

TEST_CASE("GET /state reads the snapshot: project, revision, transport", "[agent][http]")
{
    PortRig rig;
    const auto response = rig.send("GET", "/state");
    REQUIRE(response.status == 200);
    const auto state = body(response);
    CHECK(static_cast<int>(state["revision"]) == 0);
    CHECK(str(state["mode"]) == "app");
    CHECK(state["project"]["tracks"].size() == 2);
    CHECK(str(state["project"]["tracks"][0]["id"]) == "track:1");
    CHECK(static_cast<bool>(state["transport"]["playing"]) == false);
    CHECK(str(state["transport"]["meter"]) == "4/4");

    CHECK(rig.send("GET", "/state?full=1").status == 400);
}

TEST_CASE("POST /apply changes the project as the named agent, and returns what it made", "[agent][http]")
{
    LogWatch watch;
    PortRig rig;
    const auto response = rig.send("POST", "/apply",
                                   R"({"operations": [{"op": "add-track", "kind": "instrument", "name": "Bass", "instrument": "test-synth"},
                                                      {"op": "add-region", "track": "track:99", "region": {"start": 0, "length": 960, "notes": []}}],
                                       "author": "bandmate", "label": "A bass"})");
    // track:99 does not exist: the batch is refused whole.
    CHECK(response.status == 404);
    CHECK(code(response) == "not-found");
    CHECK(rig.rig.project.tracks.size() == 2);
    CHECK(watch.sink->has("port", "request"));

    const auto next = rig.rig.project.nextId;
    const auto made = rig.send("POST", "/apply",
                               R"({"operations": [{"op": "add-track", "id": "track:)" + std::to_string(next)
                                   + R"(", "kind": "instrument", "name": "Bass", "instrument": "test-synth"},
                                                  {"op": "add-region", "track": "track:)" + std::to_string(next)
                                   + R"(", "region": {"start": 0, "length": 960, "notes": [{"at": 0, "length": 480, "number": 36, "velocity": 0.9}]}}],
                                   "author": "bandmate", "label": "A bass"})");
    REQUIRE(made.status == 200);
    const auto answer = body(made);
    CHECK(static_cast<int>(answer["revision"]) == 1);
    CHECK(str(answer["created"][0]) == "track:" + std::to_string(next));
    CHECK(str(answer["created"][1]) == "region:" + std::to_string(next + 1));
    CHECK(str(answer["applied"][1]["region"]["id"]) == "region:" + std::to_string(next + 1));
    CHECK(rig.rig.project.tracks.size() == 3);
    REQUIRE_FALSE(rig.rig.changes.steps().empty());
    CHECK(rig.rig.changes.steps().back().author == Author::agent("bandmate"));
    CHECK(rig.rig.changes.steps().back().label == "A bass");

    // The snapshot follows.
    CHECK(static_cast<int>(body(rig.send("GET", "/state"))["revision"]) == 1);
}

TEST_CASE("Requests with unknown keys, bad JSON or a stale revision are refused, and change nothing", "[agent][http]")
{
    PortRig rig;
    auto response = rig.send("POST", "/apply", R"({"operations": [], "who": "me"})");
    CHECK(response.status == 400);
    CHECK(code(response) == "unknown-key");

    response = rig.send("POST", "/apply", R"({"operations": [{"op": "set", "target": "track:1", "property": "level", "value": -3, "fade": 2}]})");
    CHECK(code(response) == "unknown-key");
    CHECK(str(body(response)["error"]["message"]).starts_with("operations[0] (set)"));

    response = rig.send("POST", "/apply", "{not json");
    CHECK(response.status == 400);
    CHECK(code(response) == "bad-request");

    response = rig.send("POST", "/apply", R"({"operations": []})");
    CHECK(code(response) == "empty");

    response = rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus"}], "ifRevision": 7})");
    CHECK(response.status == 409);
    CHECK(code(response) == "changed-since");

    response = rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus"}], "author": "agent:no/slash"})");
    CHECK(code(response) == "bad-value");
    CHECK(rig.rig.changes.revision() == 0);

    CHECK(code(rig.send("GET", "/nowhere")) == "unknown-path");
    CHECK(rig.send("GET", "/nowhere").status == 404);
    const auto wrong = rig.send("GET", "/apply");
    CHECK(wrong.status == 405);
    CHECK(code(wrong) == "wrong-method");
}

TEST_CASE("Only this computer's own programs are answered", "[agent][http]")
{
    LogWatch watch;
    PortRig rig;
    auto response = rig.send("GET", "/state", {}, { { "origin", "https://example.com" } });
    CHECK(response.status == 403);
    CHECK(code(response) == "forbidden");
    CHECK(watch.sink->has("port", "refused"));

    CHECK(rig.send("GET", "/state", {}, { { "host", "evil.example:5865" } }).status == 403);
    CHECK(rig.send("GET", "/state", {}, { { "host", "127.0.0.1.evil.example" } }).status == 403);
    CHECK(rig.send("GET", "/state", {}, { { "host", "localhost:abc" } }).status == 403);
    CHECK(rig.send("POST", "/mcp", "{}", { { "origin", "null" } }).status == 403);
    CHECK(rig.send("GET", "/state", {}, { { "host", "localhost" } }).status == 200);
    CHECK(rig.send("GET", "/state", {}, { { "host", "127.0.0.1" } }).status == 200);
    CHECK(rig.send("GET", "/state", {}, { { "host", "LOCALHOST:5865" } }).status == 200);
}

TEST_CASE("Undo, redo and take back, by author", "[agent][http]")
{
    PortRig rig;
    REQUIRE(rig.send("POST", "/apply", R"({"operations": [{"op": "set", "target": "track:1", "property": "level", "value": -6.0}], "author": "bandmate"})").status == 200);
    REQUIRE(rig.rig.changes.apply({ Set { Ref::track(3), "level", -2.0 } }, Author::person(), "Person's level").ok);

    // Taking back the bandmate's step keeps the person's.
    auto response = rig.send("POST", "/take-back", R"({"author": "bandmate"})");
    REQUIRE(response.status == 200);
    CHECK(rig.rig.project.track(1)->strip.levelDb == 0.0);
    CHECK(rig.rig.project.track(3)->strip.levelDb == -2.0);
    CHECK(str(body(response)["whose"]) == "agent:bandmate");

    // Undo takes back the newest step, whoever made it: here the taking back.
    REQUIRE(rig.send("POST", "/undo").status == 200);
    CHECK(rig.rig.project.track(1)->strip.levelDb == -6.0);
    REQUIRE(rig.send("POST", "/redo", R"({"author": "bandmate"})").status == 200);
    CHECK(rig.rig.project.track(1)->strip.levelDb == 0.0);
    CHECK(code(rig.send("POST", "/redo")) == "nothing-to-redo");
    CHECK(rig.send("POST", "/redo").status == 409);

    // Another's work, by name; and an author with nothing to take back.
    REQUIRE(rig.send("POST", "/take-back", R"({"author": "bandmate", "whose": "person"})").status == 200);
    CHECK(rig.rig.project.track(3)->strip.levelDb == 0.0);
    CHECK(code(rig.send("POST", "/take-back", R"({"author": "drummer"})")) == "nothing-to-take-back");
}

TEST_CASE("A turn is begun and ended over HTTP, and taken back whole", "[agent][http]")
{
    PortRig rig;
    REQUIRE(rig.send("POST", "/turn", R"({"begin": "Verse ideas", "author": "bandmate"})").status == 200);
    CHECK(body(rig.send("GET", "/state"))["openTurns"].size() == 1);
    CHECK(code(rig.send("POST", "/turn", R"({"begin": "Again", "author": "bandmate"})")) == "turn-open");
    REQUIRE(rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus", "name": "One"}], "author": "bandmate"})").status == 200);
    REQUIRE(rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus", "name": "Two"}], "author": "bandmate"})").status == 200);
    REQUIRE(rig.send("POST", "/turn", R"({"end": true, "author": "bandmate"})").status == 200);
    CHECK(body(rig.send("GET", "/state"))["openTurns"].size() == 0);
    CHECK(rig.rig.project.busses.size() == 3);

    REQUIRE(rig.send("POST", "/take-back", R"({"author": "bandmate"})").status == 200);
    CHECK(rig.rig.project.busses.size() == 1);

    CHECK(code(rig.send("POST", "/turn", R"({"begin": "x", "end": true})")) == "bad-value");
    CHECK(code(rig.send("POST", "/turn", R"({"end": true})")) == "no-turn");
}

TEST_CASE("The transport and played notes go to the engine on the message thread", "[agent][http]")
{
    PortRig rig;
    auto response = rig.send("POST", "/transport", R"({"locate": 1920, "click": true, "play": true})");
    REQUIRE(response.status == 200);
    const auto done = body(response)["done"];
    CHECK(done.size() == 3);
    CHECK(str(done[0]) == "locate");
    CHECK(str(done[2]) == "play");
    CHECK(rig.rig.click);
    CHECK(static_cast<bool>(body(rig.send("GET", "/state"))["transport"]["click"]));

    CHECK(code(rig.send("POST", "/transport", "{}")) == "empty");
    CHECK(code(rig.send("POST", "/transport", R"({"play": true, "stop": true})")) == "bad-value");
    CHECK(code(rig.send("POST", "/transport", R"({"play": false})")) == "bad-value");
    CHECK(code(rig.send("POST", "/transport", R"({"loop": {"from": 960, "to": 960}})")) == "out-of-range");
    CHECK(rig.send("POST", "/transport", R"({"loop": {"from": 0, "to": 3840}, "record": true})").status == 200);
    CHECK(rig.rig.recording);

    response = rig.send("POST", "/notes", R"({"track": "track:1", "notes": [{"number": "C4"}, {"number": 64, "velocity": 0.5, "duration": 250}]})");
    REQUIRE(response.status == 200);
    CHECK(body(response)["notes"].size() == 2);
    CHECK(rig.dispatcher.runLater() == 2); // the notes' ends

    CHECK(code(rig.send("POST", "/notes", R"({"track": "track:3", "notes": [{"number": 60}]})")) == "not-allowed");
    CHECK(code(rig.send("POST", "/notes", R"({"track": "track:99", "notes": [{"number": 60}]})")) == "not-found");
    CHECK(code(rig.send("POST", "/notes", R"({"track": "track:1", "notes": [{"number": "H9"}]})")) == "bad-value");
    CHECK(code(rig.send("POST", "/notes", R"({"track": "track:1", "notes": [{"number": 60, "velocity": 0}]})")) == "out-of-range");
}

TEST_CASE("A held-up message thread answers busy, and nothing changes", "[agent][http]")
{
    PortRig rig;
    rig.dispatcher.refuse = true;
    const auto response = rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus"}]})");
    CHECK(response.status == 503);
    CHECK(code(response) == "busy");
    CHECK(rig.rig.project.busses.size() == 1);
    // Reads never wait for it.
    CHECK(rig.send("GET", "/state").status == 200);
}

TEST_CASE("POST /listen renders offline and answers in numbers", "[agent][http][listen]")
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("cygnus-test-listen", {}, false);
    {
        Options options;
        options.listenFolder = folder;
        PortRig rig { options };
        auto response = rig.send("POST", "/listen", R"({"track": "track:1", "seconds": 1.5, "file": true})");
        REQUIRE(response.status == 200);
        auto heard = body(response);
        CHECK(str(heard["what"]) == "track:1");
        CHECK_FALSE(static_cast<bool>(heard["silent"]));
        CHECK(static_cast<double>(heard["peakDb"][0]) > -40.0);
        CHECK(heard["bands"].size() == 8);
        CHECK(static_cast<double>(heard["start"]["seconds"]) < 0.05);
        const juce::File written { heard["file"].toString() };
        CHECK(written.existsAsFile());
        CHECK(written.isAChildOf(folder));

        // From where nothing plays, the mix is silent.
        heard = body(rig.send("POST", "/listen", R"({"from": 38400, "seconds": 0.5})"));
        CHECK(str(heard["what"]) == "mix");
        CHECK(static_cast<bool>(heard["silent"]));
        CHECK(heard["loudnessLufs"].isVoid());
        CHECK(heard["start"].isVoid());

        CHECK(code(rig.send("POST", "/listen", R"({"seconds": 31})")) == "out-of-range");
        CHECK(code(rig.send("POST", "/listen", R"({"track": "track:42"})")) == "not-found");
    }
    folder.deleteRecursively();
}

TEST_CASE("GET /describe gives the operations, the requests and the version", "[agent][http]")
{
    PortRig rig;
    const auto described = body(rig.send("GET", "/describe"));
    CHECK(described["operations"].size() == static_cast<int>(std::variant_size_v<Operation>));
    CHECK(described["requests"].size() == static_cast<int>(rig.port.actions().size()));
    CHECK(str(described["mode"]) == "app");
    CHECK_FALSE(str(described["version"]).empty());
}

TEST_CASE("A change reaches followers of /events, and ?since replays what was missed", "[agent][events]")
{
    PortRig rig;
    auto response = rig.send("GET", "/events");
    REQUIRE(response.status == 200);
    CHECK(response.contentType == "text/event-stream");
    REQUIRE(response.events);
    const auto follower = response.events;
    auto ready = follower->next(std::chrono::milliseconds { 0 });
    REQUIRE(ready);
    CHECK(ready->name == "ready");

    REQUIRE(rig.send("POST", "/apply", R"({"operations": [{"op": "add-bus", "name": "Echo"}], "author": "bandmate", "label": "Echo bus"})").status == 200);
    const auto change = follower->next(std::chrono::milliseconds { 0 });
    REQUIRE(change);
    CHECK(change->name == "change");
    CHECK(change->revision == 1);
    const auto data = PortRig::json({ 200, {}, change->data });
    CHECK(str(data["what"]) == "done");
    CHECK(str(data["author"]) == "agent:bandmate");
    CHECK(str(data["label"]) == "Echo bus");
    CHECK(str(data["operations"][0]["op"]) == "add-bus");
    CHECK(sseText(*change).starts_with("event: change\nid: 1\ndata: {"));

    // A change made in the window reaches it too.
    REQUIRE(rig.rig.changes.undo().ok);
    const auto undone = follower->next(std::chrono::milliseconds { 0 });
    REQUIRE(undone);
    CHECK(str(PortRig::json({ 200, {}, undone->data })["what"]) == "undone");

    // Catching up from revision 0: both changes, then ready.
    auto replay = rig.send("GET", "/events?since=0").events;
    REQUIRE(replay);
    CHECK(replay->next(std::chrono::milliseconds { 0 })->revision == 1);
    CHECK(replay->next(std::chrono::milliseconds { 0 })->revision == 2);
    CHECK(replay->next(std::chrono::milliseconds { 0 })->name == "ready");

    CHECK(rig.send("GET", "/events?since=40").status == 410);
    CHECK(code(rig.send("GET", "/events?since=40")) == "cannot-replay");
    CHECK(code(rig.send("GET", "/events?since=soon")) == "bad-value");
    CHECK(rig.send("GET", "/events", {}, { { "last-event-id", "1" } }).status == 200);
}

TEST_CASE("Only the latest 256 changes are kept to replay", "[agent][events]")
{
    Events events;
    events.begin(0);
    for (std::uint64_t revision = 1; revision <= 300; ++revision)
        events.publish({ "change", "{}", revision });
    CHECK(std::holds_alternative<Error>(events.follow(10)));
    CHECK(std::holds_alternative<Error>(events.follow(43)));
    const auto followed = events.follow(44);
    REQUIRE(std::holds_alternative<std::shared_ptr<Events::Follower>>(followed));
    CHECK(std::get<std::shared_ptr<Events::Follower>>(followed)->next(std::chrono::milliseconds { 0 })->revision == 45);
    CHECK(std::holds_alternative<std::shared_ptr<Events::Follower>>(events.follow(300)));
    CHECK(std::holds_alternative<Error>(events.follow(301)));
}

TEST_CASE("A follower that falls too far behind is let go", "[agent][events]")
{
    Events events;
    const auto follower = std::get<std::shared_ptr<Events::Follower>>(events.follow(std::nullopt));
    for (std::size_t i = 0; i < Events::backlog + 1; ++i)
        events.publish({ "transport", "{}", 0 });
    CHECK(follower->lost());
    CHECK_FALSE(follower->next(std::chrono::milliseconds { 0 }));
}

TEST_CASE("The transport is followed: an event when it starts, stops or moves a beat", "[agent][events]")
{
    PortRig rig;
    const auto follower = rig.send("GET", "/events").events;
    REQUIRE(follower);
    follower->next(std::chrono::milliseconds { 0 }); // ready

    rig.port.poll(); // the first poll says where it is
    auto event = follower->next(std::chrono::milliseconds { 0 });
    REQUIRE(event);
    CHECK(event->name == "transport");
    CHECK(static_cast<bool>(PortRig::json({ 200, {}, event->data })["playing"]) == false);

    rig.port.poll(); // nothing moved
    CHECK_FALSE(follower->next(std::chrono::milliseconds { 0 }));

    // The engine plays a few blocks: the playhead moves more than a beat.
    rig.rig.player.prepare(48000.0, 512);
    rig.rig.player.update(rig.rig.project);
    rig.rig.player.play();
    std::vector<float> left(512), right(512);
    float* outputs[2] = { left.data(), right.data() };
    for (int i = 0; i < 60; ++i)
        rig.rig.player.process(nullptr, 0, outputs, 2, 512);
    rig.rig.player.tidy();
    rig.port.poll();
    event = follower->next(std::chrono::milliseconds { 0 });
    REQUIRE(event);
    const auto data = PortRig::json({ 200, {}, event->data });
    CHECK(static_cast<bool>(data["playing"]));
    CHECK(static_cast<int>(data["ticks"]) > 960);
}

TEST_CASE("MCP, legacy era: initialize, then tools", "[agent][mcp]")
{
    LogWatch watch;
    PortRig rig;
    auto response = rig.send("POST", "/mcp",
                             R"({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": "2025-06-18", "capabilities": {},
                                 "clientInfo": {"name": "test", "version": "1"}}})");
    REQUIRE(response.status == 200);
    auto answer = body(response);
    CHECK(static_cast<int>(answer["id"]) == 1);
    CHECK(str(answer["result"]["protocolVersion"]) == "2025-06-18");
    CHECK(str(answer["result"]["serverInfo"]["name"]) == "CygnusX2");
    CHECK(answer["result"]["capabilities"]["tools"].isObject());
    CHECK_FALSE(str(answer["result"]["instructions"]).empty());

    // A version it does not know gets its newest legacy one.
    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 2, "method": "initialize", "params": {"protocolVersion": "2024-01-01"}})"));
    CHECK(str(answer["result"]["protocolVersion"]) == std::string { Mcp::latestLegacy });

    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "method": "notifications/initialized"})", { { "mcp-protocol-version", "2025-06-18" } });
    CHECK(response.status == 202);
    CHECK(response.body.empty());

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": "a", "method": "tools/list"})", { { "mcp-protocol-version", "2025-06-18" } }));
    const auto& tools = answer["result"]["tools"];
    REQUIRE(tools.isArray());
    std::vector<std::string> names;
    for (const auto& tool : *tools.getArray())
    {
        names.push_back(str(tool["name"]));
        CHECK(str(tool["inputSchema"]["type"]) == "object");
        CHECK_FALSE(str(tool["description"]).empty());
    }
    CHECK(names == std::vector<std::string> { "get_state", "apply", "undo", "redo", "take_back", "begin_turn", "end_turn", "transport",
                                              "play_notes", "listen", "describe" });
    CHECK(static_cast<bool>(tools[0]["annotations"]["readOnlyHint"]));

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 3, "method": "ping"})"));
    CHECK(answer["result"].isObject());
    CHECK(answer["result"]["resultType"].isVoid()); // a legacy answer has none

    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 4, "method": "tools/list"})", { { "mcp-protocol-version", "1999-01-01" } });
    CHECK(response.status == 400);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32022);
}

TEST_CASE("MCP tools call the same actions, and report refusals as tool errors", "[agent][mcp]")
{
    LogWatch watch;
    PortRig rig;
    auto answer = body(rig.send("POST", "/mcp",
                                R"({"jsonrpc": "2.0", "id": 7, "method": "tools/call", "params": {"name": "apply", "arguments":
                                    {"operations": [{"op": "add-bus", "name": "Room"}], "author": "bandmate"}}})"));
    REQUIRE(answer["result"].isObject());
    CHECK(static_cast<bool>(answer["result"]["isError"]) == false);
    const auto text = str(answer["result"]["content"][0]["text"]);
    CHECK(static_cast<int>(PortRig::json({ 200, {}, text })["revision"]) == 1);
    CHECK(rig.rig.project.busses.size() == 2);
    CHECK(rig.rig.changes.steps().back().author == Author::agent("bandmate"));

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 8, "method": "tools/call", "params": {"name": "apply", "arguments": {"operations": [{"op": "remove-bus", "id": "bus:77"}]}}})"));
    CHECK(static_cast<bool>(answer["result"]["isError"]));
    CHECK(str(answer["result"]["content"][0]["text"]).find("not-found") != std::string::npos);

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 9, "method": "tools/call", "params": {"name": "get_state", "arguments": {"extra": 1}}})"));
    CHECK(static_cast<bool>(answer["result"]["isError"]));
    CHECK(str(answer["result"]["content"][0]["text"]).find("unknown-key") != std::string::npos);

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 10, "method": "tools/call", "params": {"name": "begin_turn", "arguments": {"label": "Ideas", "author": "bandmate"}}})"));
    CHECK(static_cast<bool>(answer["result"]["isError"]) == false);
    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 11, "method": "tools/call", "params": {"name": "end_turn", "arguments": {"author": "bandmate"}}})"));
    CHECK(static_cast<bool>(answer["result"]["isError"]) == false);

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 12, "method": "tools/call", "params": {"name": "fly"}})"));
    CHECK(static_cast<int>(answer["error"]["code"]) == -32602);

    answer = body(rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 13, "method": "resources/list"})"));
    CHECK(static_cast<int>(answer["error"]["code"]) == -32601);

    auto response = rig.send("POST", "/mcp", "not json");
    CHECK(response.status == 400);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32700);
    response = rig.send("POST", "/mcp", R"([{"jsonrpc": "2.0", "id": 1, "method": "ping"}])");
    CHECK(response.status == 400);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32600);

    CHECK(rig.send("GET", "/mcp").status == 405);
    CHECK(watch.sink->has("port", "request"));
}

TEST_CASE("MCP, modern era: each request carries its version, and the headers must agree", "[agent][mcp]")
{
    PortRig rig;
    auto response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 1, "method": "server/discover", "params": {)" + modernMeta() + "}}",
                             modernHeaders("server/discover"));
    REQUIRE(response.status == 200);
    auto answer = body(response);
    CHECK(str(answer["result"]["resultType"]) == "complete");
    CHECK(answer["result"]["supportedVersions"].indexOf("2026-07-28") >= 0);
    CHECK(answer["result"]["supportedVersions"].indexOf("2025-06-18") >= 0);
    CHECK(str(answer["result"]["_meta"]["io.modelcontextprotocol/serverInfo"]["name"]) == "CygnusX2");

    response = rig.send("POST", "/mcp",
                        R"({"jsonrpc": "2.0", "id": 2, "method": "tools/call", "params": {"name": "get_state", "arguments": {}, )" + modernMeta() + "}}",
                        modernHeaders("tools/call", "get_state"));
    REQUIRE(response.status == 200);
    answer = body(response);
    CHECK(str(answer["result"]["resultType"]) == "complete");
    CHECK(static_cast<bool>(answer["result"]["isError"]) == false);

    // The headers mirror the body, or the request is refused.
    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "get_state", )" + modernMeta() + "}}",
                        modernHeaders("tools/call", "describe"));
    CHECK(response.status == 400);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32020);
    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 4, "method": "tools/list", "params": {)" + modernMeta() + "}}",
                        modernHeaders("tools/call"));
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32020);
    // A name the header carries in base64.
    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 5, "method": "tools/call", "params": {"name": "get_state", )" + modernMeta() + "}}",
                        modernHeaders("tools/call", "=?base64?Z2V0X3N0YXRl?="));
    CHECK(response.status == 200);

    // A version it does not speak is answered with those it does.
    response = rig.send("POST", "/mcp",
                        R"({"jsonrpc": "2.0", "id": 6, "method": "tools/list", "params": {"_meta": {"io.modelcontextprotocol/protocolVersion": "2030-01-01", "io.modelcontextprotocol/clientCapabilities": {}}}})",
                        { { "mcp-protocol-version", "2030-01-01" }, { "mcp-method", "tools/list" } });
    CHECK(response.status == 400);
    answer = body(response);
    CHECK(static_cast<int>(answer["error"]["code"]) == -32022);
    CHECK(answer["error"]["data"]["supported"].indexOf("2026-07-28") >= 0);

    // Capabilities are needed on every modern request.
    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 7, "method": "tools/list", "params": {"_meta": {"io.modelcontextprotocol/protocolVersion": "2026-07-28"}}})",
                        modernHeaders("tools/list"));
    CHECK(response.status == 400);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32602);

    // An unknown method is 404 in this era.
    response = rig.send("POST", "/mcp", R"({"jsonrpc": "2.0", "id": 8, "method": "prompts/list", "params": {)" + modernMeta() + "}}", modernHeaders("prompts/list"));
    CHECK(response.status == 404);
    CHECK(static_cast<int>(body(response)["error"]["code"]) == -32601);
}

TEST_CASE("Only a silent copy quits when asked", "[agent][http]")
{
    PortRig app;
    CHECK(code(app.send("POST", "/quit")) == "not-allowed");
    CHECK_FALSE(app.rig.quitAsked);

    PortRig silent { agent::Options { .mode = "silent" } };
    const auto answer = PortRig::json(silent.send("POST", "/quit"));
    CHECK(static_cast<bool>(answer["quitting"]));
    CHECK(silent.rig.quitAsked);
}

TEST_CASE("A new block, scene or clip is named among what a change made", "[agent][http]")
{
    PortRig rig;
    const auto next = rig.rig.project.nextId;
    const auto answer = PortRig::json(rig.send("POST", "/apply", R"({"operations": [
        {"op": "add-block", "owner": "master", "block": {"kind": "gain"}},
        {"op": "add-scene", "name": "Drop"},
        {"op": "put-clip", "track": "track:1", "clip": {"scene": "scene:10", "length": 960, "notes": []}}]})"));
    REQUIRE(answer["created"].size() == 3);
    CHECK(answer["created"][0].toString().toStdString() == "block:" + std::to_string(next));
    CHECK(answer["created"][1].toString().toStdString() == "scene:" + std::to_string(next + 1));
    CHECK(answer["created"][2].toString().toStdString() == "clip:" + std::to_string(next + 2));
}
