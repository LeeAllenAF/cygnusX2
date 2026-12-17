#include "core/Operation.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

namespace {

// Applies an operation that must succeed, and returns how to take it back.
std::vector<Operation> must(Project& project, const Operation& operation)
{
    auto result = applyTo(project, operation);
    REQUIRE_FALSE(result.error);
    return result.undo;
}

std::string refusal(Project& project, const Operation& operation)
{
    const auto before = project;
    const auto result = applyTo(project, operation);
    REQUIRE(result.error);
    CHECK(project == before); // a refusal changes nothing
    return result.error->code;
}

void undoAll(Project& project, const std::vector<Operation>& undo)
{
    for (const auto& operation : undo)
        must(project, operation);
}

} // namespace

TEST_CASE("References read and write as text", "[operations]")
{
    CHECK(toText(Ref::track(12)) == "track:12");
    CHECK(toText(Ref::master()) == "master");
    CHECK(refFromText("bus:3") == Ref::bus(3));
    CHECK(refFromText("master") == Ref::master());
    CHECK_FALSE(refFromText("track:0"));
    CHECK_FALSE(refFromText("track:3x"));
    CHECK_FALSE(refFromText("master:1"));
    CHECK_FALSE(refFromText("lane:2"));
}

TEST_CASE("A new track gets the next id and a name, and undo takes it away", "[operations]")
{
    Project project;
    const auto undo = must(project, AddTrack {});
    REQUIRE(project.tracks.size() == 1);
    CHECK(project.tracks[0].id == 1);
    CHECK(project.tracks[0].name == "Instrument 1");
    CHECK(project.nextId == 2);

    undoAll(project, undo);
    CHECK(project.tracks.empty());
    CHECK(project.nextId == 2); // ids are never handed out twice
}

TEST_CASE("Ids name one thing of any kind", "[operations]")
{
    Project project;
    must(project, AddTrack {});
    must(project, AddBus {});
    CHECK(project.busses[0].id == 2);
    CHECK(refusal(project, AddGroup { 1, "Taken", 0 }) == "exists");
}

TEST_CASE("Set checks the property and its value, and keeps the property's type", "[operations]")
{
    Project project;
    must(project, AddTrack {});
    const auto track = Ref::track(1);

    CHECK(refusal(project, Set { track, "level", 12.0 }) == "out-of-range");
    CHECK(refusal(project, Set { track, "level", std::string { "loud" } }) == "bad-value");
    CHECK(refusal(project, Set { track, "volume", 0.0 }) == "unknown-property");
    CHECK(refusal(project, Set { Ref::track(99), "level", 0.0 }) == "not-found");
    CHECK(refusal(project, Set { track, "name", std::string {} }) == "bad-value");

    const auto result = applyTo(project, Set { track, "level", std::int64_t { -6 } });
    REQUIRE_FALSE(result.error);
    CHECK(project.tracks[0].strip.levelDb == -6.0);
    CHECK(std::get<Set>(result.done).value == Value { -6.0 });
}

TEST_CASE("A track names its instrument by an id the engine knows", "[operations]")
{
    Project project;
    must(project, AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" });
    CHECK(project.tracks[0].instrument == "test-synth");
    CHECK(refusal(project, Set { Ref::track(1), "instrument", std::string { "Test Synth!" } }) == "bad-value");
    must(project, Set { Ref::track(1), "instrument", std::string {} });
    CHECK(project.tracks[0].instrument.empty());
}

TEST_CASE("Taking a group away moves what was in it up, and undo files it back", "[operations]")
{
    Project project;
    must(project, AddGroup { 0, "Outer", 0 });       // group:1
    must(project, AddGroup { 0, "Inner", 1 });       // group:2
    must(project, AddTrack {});                      // track:3
    must(project, Set { Ref::track(3), "group", std::int64_t { 2 } });
    const auto before = project;

    const auto undo = must(project, RemoveGroup { 2 });
    CHECK(project.track(3)->group == 1);
    undoAll(project, undo);
    CHECK(project == before);
}

TEST_CASE("A group cannot go inside itself", "[operations]")
{
    Project project;
    must(project, AddGroup {});                      // group:1
    must(project, AddGroup { 0, "Inner", 1 });       // group:2
    CHECK(refusal(project, Set { Ref::group(1), "parent", std::int64_t { 2 } }) == "would-loop");
    CHECK(refusal(project, Set { Ref::group(1), "parent", std::int64_t { 1 } }) == "would-loop");
}

TEST_CASE("Sound can never come back round to where it left", "[operations]")
{
    Project project;
    must(project, AddBus { 0, -1, "A" }); // bus:1
    must(project, AddBus { 0, -1, "B" }); // bus:2
    must(project, AddBus { 0, -1, "C" }); // bus:3
    must(project, SetOutput { Ref::bus(1), Ref::bus(2) });
    must(project, SetSend { Ref::bus(2), 3, -6.0, false });

    CHECK(refusal(project, SetOutput { Ref::bus(3), Ref::bus(1) }) == "would-loop");
    CHECK(refusal(project, SetSend { Ref::bus(3), 1, 0.0, false }) == "would-loop");
    CHECK(refusal(project, SetOutput { Ref::bus(1), Ref::bus(1) }) == "would-loop");
    CHECK(refusal(project, SetOutput { Ref::bus(1), Ref::track(9) }) == "bad-value");
}

TEST_CASE("Taking a bus away sends its strips to the master, and undo puts every route back", "[operations]")
{
    Project project;
    must(project, AddTrack {});                              // track:1
    must(project, AddBus {});                                // bus:2
    must(project, AddBus {});                                // bus:3
    must(project, SetOutput { Ref::track(1), Ref::bus(2) });
    must(project, SetSend { Ref::track(1), 3, -12.0, true });
    must(project, SetSend { Ref::bus(2), 3, -3.0, false });
    const auto before = project;

    const auto undo = must(project, RemoveBus { 3 });
    CHECK(project.track(1)->strip.sends.empty());
    CHECK(project.bus(2)->strip.sends.empty());
    undoAll(project, undo);
    CHECK(project == before);

    const auto again = must(project, RemoveBus { 2 });
    CHECK(project.track(1)->strip.output == Ref::master());
    undoAll(project, again);
    CHECK(project == before);
}

TEST_CASE("Meters, tempos and keys change through operations, and the first stays", "[operations]")
{
    Project project;
    CHECK(refusal(project, SetMeter { 4, Meter { 7, 6 } }) == "bad-value");
    CHECK(refusal(project, RemoveMeter { 0 }) == "not-allowed");
    CHECK(refusal(project, SetTempo { 0, 1000.0 }) == "out-of-range");
    CHECK(refusal(project, RemoveTempo { 960 }) == "not-found");
    CHECK(refusal(project, SetKey { 0, Key { 12, 1 } }) == "bad-value");

    const auto before = project;
    const auto meter = must(project, SetMeter { 4, Meter { 7, 8 } });
    const auto tempo = must(project, SetTempo { 0, 90.0 });
    const auto key = must(project, SetKey { 3840, Key { 9, *scaleCalled("minor") } });
    CHECK(project.time.meters.at(5) == Meter { 7, 8 });
    CHECK(project.time.keys.at(4000).name() == "A Minor");

    undoAll(project, key);
    undoAll(project, tempo);
    undoAll(project, meter);
    CHECK(project == before);
}

TEST_CASE("Moving a track keeps every other track in order", "[operations]")
{
    Project project;
    for (int i = 0; i < 4; ++i)
        must(project, AddTrack {});
    const auto undo = must(project, MoveTrack { 1, 99 });
    CHECK(project.tracks.back().id == 1);
    CHECK(project.tracks.front().id == 2);
    undoAll(project, undo);
    CHECK(project.tracks.front().id == 1);
}
