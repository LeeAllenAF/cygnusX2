#include "core/Operation.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

namespace {

std::vector<Operation> must(Project& project, const Operation& operation)
{
    auto result = applyTo(project, operation);
    INFO((result.error ? result.error->message : std::string {}));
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

GridCable cable(std::uint64_t fromBlock, int fromPort, std::uint64_t toBlock, int toPort)
{
    return { { fromBlock, fromPort }, { toBlock, toPort } };
}

// A kit (track:1) with four outputs, a synth (track:2), and a bus (bus:3).
Project withTracks()
{
    Project project;
    must(project, AddTrack { 0, TrackKind::instrument, -1, "Kit", "test-kit" });
    must(project, AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" });
    must(project, AddBus { 0, -1, "Room" });
    return project;
}

} // namespace

TEST_CASE("A block goes on the grid of a track, a bus or the master, and comes off again", "[operations][grid]")
{
    auto project = withTracks();
    const auto before = project;
    const auto undo = must(project, AddBlock { Ref::track(2), { 0, "delay", { { "time", 125.0 } } } });
    REQUIRE(project.tracks[1].grid.blocks.size() == 1);
    const auto& added = project.tracks[1].grid.blocks[0];
    CHECK(added.id == 4);
    CHECK(project.exists(Ref::block(4)));
    CHECK(property(project, Ref::block(4), "time") == Value { 125.0 });
    CHECK(property(project, Ref::block(4), "feedback") == Value { 0.3 }); // its standard, as it was never set
    undoAll(project, undo);
    CHECK(project.tracks == before.tracks);

    must(project, AddBlock { Ref::bus(3), { 0, "gain", {} } });
    must(project, AddBlock { Ref::master(), { 0, "lfo", {} } });
    CHECK(project.busses[0].grid.blocks.size() == 1);
    CHECK(project.master.grid.blocks.size() == 1);

    CHECK(refusal(project, AddBlock { Ref::track(2), { 0, "reverb", {} } }) == "not-found");
    CHECK(refusal(project, AddBlock { Ref::track(2), { 0, "delay", { { "colour", 1.0 } } } }) == "unknown-property");
    CHECK(refusal(project, AddBlock { Ref::track(2), { 0, "delay", { { "time", 9000.0 } } } }) == "out-of-range");
    CHECK(refusal(project, AddBlock { Ref::track(99), { 0, "delay", {} } }) == "not-found");
    CHECK(refusal(project, AddBlock { Ref::track(2), { 1, "delay", {} } }) == "exists"); // the id of the kit's track
}

TEST_CASE("A block's settings are set one by one, within their range", "[operations][grid]")
{
    auto project = withTracks();
    must(project, AddBlock { Ref::track(2), { 0, "delay", {} } });
    const auto undo = must(project, Set { Ref::block(4), "mix", 0.5 });
    CHECK(property(project, Ref::block(4), "mix") == Value { 0.5 });
    undoAll(project, undo);
    CHECK(property(project, Ref::block(4), "mix") == Value { 0.3 });
    CHECK(refusal(project, Set { Ref::block(4), "mix", 2.0 }) == "out-of-range");
    CHECK(refusal(project, Set { Ref::block(4), "depth", 0.5 }) == "unknown-property");
    CHECK(refusal(project, Set { Ref::block(4), "mix", std::string { "half" } }) == "bad-value");
    CHECK(refusal(project, Set { Ref::block(99), "mix", 0.5 }) == "not-found");
}

TEST_CASE("Cables join ports that exist and carry the same signal, without loops", "[operations][grid]")
{
    auto project = withTracks();
    const auto lead = Ref::track(2);
    must(project, AddBlock { lead, { 0, "gain", {} } }); // block:4
    must(project, AddBlock { lead, { 0, "delay", {} } }); // block:5
    must(project, AddBlock { lead, { 0, "lfo", {} } });  // block:6

    const auto undo = must(project, Connect { lead, cable(0, 0, 4, 0) });
    CHECK(project.tracks[1].grid.cables.size() == 1);
    undoAll(project, undo);
    CHECK(project.tracks[1].grid.cables.empty());

    must(project, Connect { lead, cable(0, 0, 4, 0) }); // the synth into the gain
    must(project, Connect { lead, cable(4, 0, 5, 0) }); // the gain into the delay
    must(project, Connect { lead, cable(5, 0, 0, 0) }); // the delay out
    must(project, Connect { lead, cable(6, 0, 4, 1) }); // the LFO moves the gain

    CHECK(refusal(project, Connect { lead, cable(0, 0, 4, 0) }) == "exists");
    CHECK(refusal(project, Connect { lead, cable(5, 0, 4, 0) }) == "would-loop");
    CHECK(refusal(project, Connect { lead, cable(6, 0, 5, 0) }) == "bad-value"); // modulation into audio
    CHECK(refusal(project, Connect { lead, cable(0, 0, 4, 1) }) == "bad-value"); // audio into modulation
    CHECK(refusal(project, Connect { lead, cable(0, 1, 4, 0) }) == "not-found"); // a synth has one output
    CHECK(refusal(project, Connect { lead, cable(4, 0, 0, 1) }) == "not-found"); // a grid has one output
    CHECK(refusal(project, Connect { lead, cable(4, 0, 6, 0) }) == "not-found"); // an LFO has no inputs
    CHECK(refusal(project, Connect { Ref::track(1), cable(0, 0, 4, 0) }) == "not-found"); // block:4 is on another grid
    CHECK(refusal(project, Disconnect { lead, cable(0, 0, 5, 0) }) == "not-found");

    // The kit's grid has a point for each of its four outputs.
    must(project, AddBlock { Ref::track(1), { 0, "gain", {} } }); // block:7
    must(project, Connect { Ref::track(1), cable(0, 3, 7, 0) });
    CHECK(refusal(project, Connect { Ref::track(1), cable(0, 4, 7, 0) }) == "not-found");
}

TEST_CASE("Taking a block off takes its cables, and undo brings both back", "[operations][grid]")
{
    auto project = withTracks();
    const auto lead = Ref::track(2);
    must(project, AddBlock { lead, { 0, "gain", { { "gain", -6.0 } } } });
    must(project, AddBlock { lead, { 0, "lfo", {} } });
    must(project, Connect { lead, cable(0, 0, 4, 0) });
    must(project, Connect { lead, cable(4, 0, 0, 0) });
    must(project, Connect { lead, cable(5, 0, 4, 1) });
    const auto before = project;

    const auto undo = must(project, RemoveBlock { 4 });
    CHECK(project.tracks[1].grid.blocks.size() == 1);
    CHECK(project.tracks[1].grid.cables.empty());
    CHECK_FALSE(project.exists(Ref::block(4)));
    undoAll(project, undo);
    CHECK(project.tracks[1].grid.blocks.size() == 2);
    CHECK(project.tracks[1].grid.cables.size() == 3);
    CHECK(property(project, Ref::block(4), "gain") == Value { -6.0 });
    CHECK(refusal(project, RemoveBlock { 99 }) == "not-found");
}

TEST_CASE("An instrument's settings are set by name, and its outputs cannot vanish under a cable", "[operations][grid]")
{
    auto project = withTracks();
    const auto kit = Ref::track(1);
    const auto undo = must(project, Set { kit, "instrument.level", -6.0 });
    CHECK(property(project, kit, "instrument.level") == Value { -6.0 });
    undoAll(project, undo);
    CHECK(property(project, kit, "instrument.level") == Value { 0.0 });
    CHECK(property(project, kit, "instrument.outputs") == Value { 4.0 });
    CHECK(refusal(project, Set { kit, "instrument.level", 60.0 }) == "out-of-range");
    CHECK(refusal(project, Set { kit, "instrument.attack", 1.0 }) == "unknown-property"); // a synth's, not a kit's
    CHECK(refusal(project, Set { kit, "instrument.outputs", 2.5 }) == "out-of-range");
    CHECK(project.gridPoints(kit).size() == 4);

    // A cable from the kit's third output keeps it from having fewer than three.
    must(project, AddBlock { kit, { 0, "gain", {} } });
    must(project, Connect { kit, cable(0, 2, 4, 0) });
    must(project, Set { kit, "instrument.outputs", 3.0 });
    CHECK(project.gridPoints(kit).size() == 3);
    CHECK(refusal(project, Set { kit, "instrument.outputs", 2.0 }) == "in-use");
    CHECK(refusal(project, Set { kit, "instrument", std::string { "test-synth" } }) == "in-use");

    // Without the cable, both may change. The kit's settings stay, for when it comes back.
    must(project, Disconnect { kit, cable(0, 2, 4, 0) });
    must(project, Set { kit, "instrument", std::string { "test-synth" } });
    CHECK(project.gridPoints(kit).size() == 1);
    CHECK(refusal(project, Set { kit, "instrument.outputs", 2.0 }) == "unknown-property");
    must(project, Set { kit, "instrument", std::string { "test-kit" } });
    CHECK(project.gridPoints(kit).size() == 3);
}

TEST_CASE("Ids of blocks are the project's, shared with every other kind", "[operations][grid]")
{
    auto project = withTracks();
    must(project, AddBlock { Ref::master(), { 0, "gain", {} } });
    must(project, AddTrack { 0, TrackKind::audio, -1, "Vocal", {} });
    CHECK(project.tracks.back().id == 5);
    CHECK(refusal(project, AddTrack { 4, TrackKind::audio, -1, "Twice", {} }) == "exists");
    CHECK(project.block(4)->owner == Ref::master());
    CHECK(project.gridPoints(Ref::track(5)).size() == 1);
    CHECK(project.gridPoints(Ref::bus(3)).size() == 1);
}
