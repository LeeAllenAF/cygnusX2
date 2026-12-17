#include "core/Operation.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

namespace {

std::vector<Operation> must(Project& project, const Operation& operation)
{
    auto result = applyTo(project, operation);
    if (result.error)
        FAIL(result.error->message);
    return result.undo;
}

std::string refusal(Project& project, const Operation& operation)
{
    const auto before = project;
    const auto result = applyTo(project, operation);
    REQUIRE(result.error);
    CHECK(project == before);
    return result.error->code;
}

void undoAll(Project& project, const std::vector<Operation>& undo)
{
    for (const auto& operation : undo)
        must(project, operation);
}

// An audio track (track:1) with a recording of 96000 frames at 48 kHz (recording:2), and an instrument track (track:3).
Project withTracks()
{
    Project project;
    must(project, AddTrack { 0, TrackKind::audio, -1, "Vocal", {} });
    must(project, AddRecording { { 0, "Take", "Take 1.wav", 2, 48000.0, 96000 } });
    must(project, AddTrack { 0, TrackKind::instrument, -1, "Keys", "test-synth" });
    return project;
}

Region audioRegion(Ticks start, std::int64_t frames)
{
    Region region;
    region.start = start;
    region.recording = 2;
    region.frames = frames;
    return region;
}

} // namespace

TEST_CASE("An audio region plays a stretch inside its recording", "[regions]")
{
    auto project = withTracks();
    must(project, AddRegion { 1, audioRegion(960, 48000), -1 });
    REQUIRE(project.track(1)->regions.size() == 1);
    CHECK(project.track(1)->regions[0].name == "Take");
    CHECK(project.endOf(*project.track(1), project.track(1)->regions[0]) == 960 + 1920); // one second at 120 beats a minute

    CHECK(refusal(project, AddRegion { 1, audioRegion(0, 100000), -1 }) == "out-of-range");
    CHECK(refusal(project, AddRegion { 3, audioRegion(0, 1000), -1 }) == "bad-value"); // an instrument track holds notes
    auto missing = audioRegion(0, 10);
    missing.recording = 99;
    CHECK(refusal(project, AddRegion { 1, missing, -1 }) == "not-found");
}

TEST_CASE("A recording a region plays cannot leave the pool", "[regions]")
{
    auto project = withTracks();
    must(project, AddRegion { 1, audioRegion(0, 1000), -1 });
    CHECK(refusal(project, RemoveRecording { 2 }) == "in-use");
    CHECK(refusal(project, AddRecording { { 0, "Bad", "../escape.wav", 2, 48000.0, 10 } }) == "bad-value");
}

TEST_CASE("Splitting an audio region cuts its frames where the time line says", "[regions]")
{
    auto project = withTracks();
    must(project, AddRegion { 1, audioRegion(0, 96000), -1 }); // region:4, two seconds
    const auto before = project;

    // Half a second in: 960 ticks at 120 beats a minute, 24000 frames.
    const auto undo = must(project, SplitRegion { 4, 960, 0 });
    const auto& regions = project.track(1)->regions;
    REQUIRE(regions.size() == 2);
    CHECK(regions[0].frames == 24000);
    CHECK(regions[1].start == 960);
    CHECK(regions[1].offset == 24000);
    CHECK(regions[1].frames == 72000);
    undoAll(project, undo);
    auto expected = before;
    expected.nextId = project.nextId; // the new region's id is never handed out again
    CHECK(project == expected);

    CHECK(refusal(project, SplitRegion { 4, 0, 0 }) == "out-of-range");
}

TEST_CASE("Splitting a reversed region keeps what each part plays", "[regions]")
{
    auto project = withTracks();
    auto reversed = audioRegion(0, 96000);
    reversed.reversed = true;
    must(project, AddRegion { 1, reversed, -1 });
    must(project, SplitRegion { 4, 960, 0 });
    const auto& regions = project.track(1)->regions;
    // Backwards, the first half second plays the last 24000 frames.
    CHECK(regions[0].offset == 72000);
    CHECK(regions[0].frames == 24000);
    CHECK(regions[1].offset == 0);
    CHECK(regions[1].frames == 72000);
}

TEST_CASE("Splitting a region of notes shares its notes at the cut", "[regions]")
{
    auto project = withTracks();
    Region notes;
    notes.start = 0;
    notes.length = 3840;
    notes.notes = { { 0, 960, 60, 0.8 }, { 1440, 960, 62, 0.8 }, { 2880, 480, 64, 0.8 } };
    must(project, AddRegion { 3, notes, -1 }); // region:4
    must(project, SplitRegion { 4, 1920, 0 });
    const auto& regions = project.track(3)->regions;
    REQUIRE(regions.size() == 2);
    REQUIRE(regions[0].notes.size() == 2);
    CHECK(regions[0].notes[1].length == 480); // cut off at the split
    REQUIRE(regions[1].notes.size() == 1);
    CHECK(regions[1].notes[0].at == 960);
    CHECK(regions[1].length == 1920);
}

TEST_CASE("Notes must fit their region, in order", "[regions]")
{
    auto project = withTracks();
    Region notes;
    notes.length = 960;
    notes.notes = { { 960, 10, 60, 0.8 } };
    CHECK(refusal(project, AddRegion { 3, notes, -1 }) == "bad-value");
    notes.notes = { { 480, 10, 60, 0.8 }, { 0, 10, 62, 0.8 } };
    CHECK(refusal(project, AddRegion { 3, notes, -1 }) == "bad-value");
    notes.notes = { { 0, 10, 60, 0.0 } };
    CHECK(refusal(project, AddRegion { 3, notes, -1 }) == "bad-value");
}

TEST_CASE("Regions move along the time line and between tracks of their kind", "[regions]")
{
    auto project = withTracks();
    must(project, AddTrack { 0, TrackKind::audio, -1, "Second", {} }); // track:4
    must(project, AddRegion { 1, audioRegion(0, 1000), -1 });           // region:5
    const auto before = project;
    const auto undo = must(project, MoveRegion { 5, 3840, 4 });
    CHECK(project.track(1)->regions.empty());
    CHECK(project.track(4)->regions[0].start == 3840);
    CHECK(refusal(project, MoveRegion { 5, 0, 3 }) == "bad-value");
    undoAll(project, undo);
    CHECK(project == before);
}

TEST_CASE("A region's gain, fades and direction are properties", "[regions]")
{
    auto project = withTracks();
    must(project, AddRegion { 1, audioRegion(0, 1000), -1 }); // region:4
    must(project, Set { Ref::region(4), "gain", -6.0 });
    must(project, Set { Ref::region(4), "fade-in", std::int64_t { 100 } });
    must(project, Set { Ref::region(4), "reversed", true });
    const auto& region = project.track(1)->regions[0];
    CHECK(region.gainDb == -6.0);
    CHECK(region.fadeIn == 100);
    CHECK(region.reversed);
    CHECK(refusal(project, Set { Ref::region(4), "fade-out", std::int64_t { 950 } }) == "out-of-range"); // longer than what is left
    CHECK(refusal(project, Set { Ref::track(1), "input-channels", std::int64_t { 3 } }) == "out-of-range");
    must(project, Set { Ref::track(1), "armed", true });
    CHECK(project.track(1)->armed);
}
