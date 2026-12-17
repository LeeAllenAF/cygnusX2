#include "core/Clips.h"
#include "core/History.h"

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

// An audio track (track:1) with a recording of 96000 frames at 48 kHz (recording:2), an instrument track (track:3), and
// two scenes (scene:4, scene:5).
Project withScenes()
{
    Project project;
    must(project, AddTrack { 0, TrackKind::audio, -1, "Vocal", {} });
    must(project, AddRecording { { 0, "Take", "Take 1.wav", 2, 48000.0, 96000 } });
    must(project, AddTrack { 0, TrackKind::instrument, -1, "Keys", "test-synth" });
    must(project, AddScene { {}, -1 });
    must(project, AddScene { {}, -1 });
    return project;
}

Clip notesClip(std::uint64_t scene, Ticks length = 3840)
{
    Clip clip;
    clip.scene = scene;
    clip.content.length = length;
    clip.content.notes = { { 0, 480, 60, 0.8 }, { 1920, 480, 67, 0.8 } };
    return clip;
}

Clip audioClip(std::uint64_t scene, std::int64_t frames = 48000)
{
    Clip clip;
    clip.scene = scene;
    clip.content.recording = 2;
    clip.content.frames = frames;
    return clip;
}

} // namespace

TEST_CASE("Scenes are rows that are added, named, moved and taken away", "[clips]")
{
    Project project;
    const auto added = must(project, AddScene { {}, -1 });
    must(project, AddScene { { 0, "Chorus" }, 0 });
    REQUIRE(project.scenes.size() == 2);
    CHECK(project.scenes[0].name == "Chorus");
    CHECK(project.scenes[1].name == "Scene 1");
    CHECK(project.scenes[1].id == 1);

    must(project, Set { Ref::scene(1), "name", std::string { "Verse" } });
    CHECK(project.scene(1)->name == "Verse");
    CHECK(refusal(project, Set { Ref::scene(1), "colour", std::int64_t { 3 } }) == "unknown-property");
    CHECK(refusal(project, Set { Ref::scene(9), "name", std::string { "Nowhere" } }) == "not-found");

    const auto before = project;
    const auto moved = must(project, MoveScene { 1, 0 });
    CHECK(project.scenes[0].id == 1);
    undoAll(project, moved);
    CHECK(project == before);

    CHECK(refusal(project, MoveScene { 9, 0 }) == "not-found");
    CHECK(refusal(project, AddScene { { 1, "Again" }, -1 }) == "exists");
    CHECK(refusal(project, AddScene { { 0, std::string(201, 'x') }, -1 }) == "out-of-range");
    CHECK(refusal(project, RemoveScene { 9 }) == "not-found");
}

TEST_CASE("A clip goes in its scene's slot on a track, in place of what was there", "[clips]")
{
    auto project = withScenes();
    const auto first = must(project, PutClip { 3, notesClip(4) }); // clip:6
    REQUIRE(project.track(3)->clips.size() == 1);
    const auto& clip = project.track(3)->clips[0];
    CHECK(clip.id == 6);
    CHECK(clip.content.name == "Keys"); // named after its track, as a region is
    CHECK(project.clip(6)->track == project.track(3));

    // Another clip in the same slot takes its place; undo brings the first one back.
    const auto withFirst = project;
    const auto second = must(project, PutClip { 3, notesClip(4, 7680) }); // clip:7
    REQUIRE(project.track(3)->clips.size() == 1);
    CHECK(project.track(3)->clips[0].id == 7);
    CHECK_FALSE(project.clip(6));
    undoAll(project, second);
    auto expected = withFirst;
    expected.nextId = project.nextId;
    CHECK(project == expected);

    // Its own id changes what it holds.
    auto changed = notesClip(4, 960);
    changed.id = 6;
    changed.content.notes = { { 0, 100, 72, 1.0 } };
    must(project, PutClip { 3, changed });
    CHECK(project.clip(6)->clip().content.length == 960);

    // A clip in another scene is a second clip; one with an id in use elsewhere is refused.
    must(project, PutClip { 3, notesClip(5) }); // clip:8
    CHECK(project.track(3)->clips.size() == 2);
    auto taken = notesClip(5);
    taken.id = 6;
    CHECK(refusal(project, PutClip { 3, taken }) == "exists");

    undoAll(project, first);
    CHECK(project.track(3)->clips.size() == 1); // clip:8 stays: only the first step was undone
}

TEST_CASE("A clip's content is held to a region's rules, starting at 0", "[clips]")
{
    auto project = withScenes();
    CHECK(refusal(project, PutClip { 3, audioClip(4) }) == "bad-value");  // an instrument track holds notes
    CHECK(refusal(project, PutClip { 1, notesClip(4) }) == "not-found");  // an audio clip plays a recording
    CHECK(refusal(project, PutClip { 1, audioClip(4, 100000) }) == "out-of-range");
    CHECK(refusal(project, PutClip { 9, notesClip(4) }) == "not-found");
    CHECK(refusal(project, PutClip { 3, notesClip(9) }) == "not-found");
    auto late = notesClip(4);
    late.content.start = 960;
    CHECK(refusal(project, PutClip { 3, late }) == "bad-value");
    auto empty = notesClip(4, 0);
    empty.content.notes.clear();
    CHECK(refusal(project, PutClip { 3, empty }) == "out-of-range");
    must(project, PutClip { 1, audioClip(4) });
    CHECK(project.track(1)->clips[0].content.name == "Take"); // named after its recording
}

TEST_CASE("Removing a scene removes its clips, and undo brings back every one", "[clips]")
{
    auto project = withScenes();
    must(project, PutClip { 3, notesClip(4) });
    must(project, PutClip { 1, audioClip(4) });
    must(project, PutClip { 3, notesClip(5) });
    must(project, Set { Ref::clip(7), "gain", -3.0 });
    const auto before = project;

    const auto undo = must(project, RemoveScene { 4 });
    CHECK(project.scenes.size() == 1);
    CHECK(project.track(1)->clips.empty());
    REQUIRE(project.track(3)->clips.size() == 1);
    CHECK(project.track(3)->clips[0].scene == 5);
    undoAll(project, undo);
    CHECK(project == before);

    const auto removed = must(project, RemoveClip { 6 });
    CHECK_FALSE(project.clip(6));
    undoAll(project, removed);
    CHECK(project == before);
    CHECK(refusal(project, RemoveClip { 99 }) == "not-found");
}

TEST_CASE("A clip's name, gain, fades and direction are properties, as a region's are", "[clips]")
{
    auto project = withScenes();
    must(project, PutClip { 1, audioClip(4, 1000) }); // clip:6
    must(project, Set { Ref::clip(6), "name", std::string { "Hook" } });
    must(project, Set { Ref::clip(6), "gain", -6.0 });
    must(project, Set { Ref::clip(6), "fade-in", std::int64_t { 100 } });
    must(project, Set { Ref::clip(6), "reversed", true });
    const auto& content = project.track(1)->clips[0].content;
    CHECK(content.name == "Hook");
    CHECK(content.gainDb == -6.0);
    CHECK(content.fadeIn == 100);
    CHECK(content.reversed);
    CHECK(property(project, Ref::clip(6), "fade-in") == Value { std::int64_t { 100 } });
    CHECK(refusal(project, Set { Ref::clip(6), "fade-out", std::int64_t { 950 } }) == "out-of-range");
    CHECK(refusal(project, Set { Ref::clip(6), "gain", 30.0 }) == "out-of-range");
    CHECK(refusal(project, Set { Ref::clip(6), "start", std::int64_t { 3 } }) == "unknown-property");
}

TEST_CASE("The launch quantize is a length in ticks from 0 up", "[clips]")
{
    Project project;
    CHECK(project.launchQuantize == 3840); // a bar of 4/4
    must(project, Set { Ref::project(), "launch-quantize", std::int64_t { 0 } });
    CHECK(project.launchQuantize == 0);
    const auto undo = must(project, Set { Ref::project(), "launch-quantize", 960.0 });
    CHECK(project.launchQuantize == 960);
    undoAll(project, undo);
    CHECK(project.launchQuantize == 0);
    CHECK(refusal(project, Set { Ref::project(), "launch-quantize", std::int64_t { -1 } }) == "out-of-range");
    CHECK(refusal(project, Set { Ref::project(), "launch-quantize", 0.5 }) == "bad-value");
}

TEST_CASE("A recording a clip plays cannot leave the pool", "[clips]")
{
    auto project = withScenes();
    must(project, PutClip { 1, audioClip(4) });
    CHECK(refusal(project, RemoveRecording { 2 }) == "in-use");
}

TEST_CASE("A track brought back keeps the clips whose scenes are still there", "[clips]")
{
    auto project = withScenes();
    must(project, PutClip { 3, notesClip(4) });
    must(project, PutClip { 3, notesClip(5) });
    const auto undo = must(project, RemoveTrack { 3 });
    must(project, RemoveScene { 4 });
    undoAll(project, undo);
    REQUIRE(project.track(3)->clips.size() == 1);
    CHECK(project.track(3)->clips[0].scene == 5);
}

TEST_CASE("Scenes and clips share ids with every other kind, and read and write as text", "[clips]")
{
    auto project = withScenes();
    CHECK(refusal(project, AddScene { { 3, "Taken" }, -1 }) == "exists");
    auto clip = notesClip(4);
    clip.id = 5;
    CHECK(refusal(project, PutClip { 3, clip }) == "exists");
    CHECK(toText(Ref::scene(4)) == "scene:4");
    CHECK(refFromText("clip:12") == Ref::clip(12));
    CHECK(refFromText("scene:4") == Ref::scene(4));
}

TEST_CASE("To Song puts copies of a clip on its track's lane, one after another, as one step", "[clips]")
{
    auto project = withScenes();
    History history { project };
    REQUIRE(history.apply({ PutClip { 3, notesClip(4, 7680) }, PutClip { 1, audioClip(4, 48000) } }, Author::person(), "Clips").ok);
    const auto before = project;

    const auto notes = clipToSong(project, 6, 3840, 3);
    REQUIRE_FALSE(notes.error);
    REQUIRE(history.apply(notes.operations, Author::person(), "To Song").ok);
    const auto& regions = project.track(3)->regions;
    REQUIRE(regions.size() == 3);
    CHECK(regions[0].start == 3840);
    CHECK(regions[1].start == 3840 + 7680);
    CHECK(regions[2].start == 3840 + 2 * 7680);
    CHECK(regions[2].notes == project.track(3)->clips[0].content.notes);
    CHECK(regions[2].length == 7680);

    // An audio clip of one second follows itself every 1920 ticks at 120 beats a minute.
    const auto audio = clipToSong(project, 7, 0, 2);
    REQUIRE(history.apply(audio.operations, Author::person(), "To Song").ok);
    REQUIRE(project.track(1)->regions.size() == 2);
    CHECK(project.track(1)->regions[1].start == 1920);
    CHECK(project.track(1)->regions[1].recording == 2);

    history.undo();
    history.undo();
    auto expected = before;
    expected.nextId = project.nextId;
    CHECK(project == expected);

    CHECK(clipToSong(project, 99, 0, 1).error->code == "not-found");
    CHECK(clipToSong(project, 6, -1, 1).error->code == "out-of-range");
    CHECK(clipToSong(project, 6, 0, 0).error->code == "out-of-range");
    CHECK(clipToSong(project, 6, 0, 0).operations.empty());
}

TEST_CASE("To Clip puts a region in a scene's slot on its track, and the region stays", "[clips]")
{
    auto project = withScenes();
    Region figure;
    figure.start = 7680;
    figure.length = 1920;
    figure.notes = { { 0, 240, 64, 0.5 } };
    must(project, AddRegion { 3, figure, -1 }); // region:6
    History history { project };

    const auto made = regionToClip(project, 6, 5);
    REQUIRE_FALSE(made.error);
    const auto outcome = history.apply(made.operations, Author::person(), "To Clip");
    REQUIRE(outcome.ok);
    REQUIRE(outcome.created.size() == 1);
    CHECK(outcome.created[0] == Ref::clip(7));
    const auto& clip = project.clip(7)->clip();
    CHECK(clip.scene == 5);
    CHECK(clip.content.start == 0);
    CHECK(clip.content.length == 1920);
    CHECK(clip.content.notes == figure.notes);
    CHECK(project.track(3)->regions.size() == 1);

    CHECK(regionToClip(project, 99, 5).error->code == "not-found");
    CHECK(regionToClip(project, 6, 99).error->code == "not-found");
}
