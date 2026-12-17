#include "files/AudioFiles.h"
#include "files/ProjectFiles.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

namespace {

const Author person = Author::person();

// A project folder under the system's temporary folder, gone when the test ends.
struct TemporaryFolder
{
    juce::File folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("cygnus-project-test", "");
    ~TemporaryFolder() { folder.deleteRecursively(); }
};

// A project with something of everything in it.
Project fullProject(History& history)
{
    history.apply({ AddGroup { 0, "Drums", 0 },                                  // group:1
                    AddTrack { 0, TrackKind::instrument, -1, "Kick", "test-kit" }, // track:2
                    AddTrack { 0, TrackKind::audio, -1, "Vocal \"take 2\"" },    // track:3
                    AddBus { 0, -1, "Reverb" },                                  // bus:4
                    AddBus { 0, -1, "Drum bus" } },                              // bus:5
                  person, "Set up");
    history.apply({ Set { Ref::track(2), "group", std::int64_t { 1 } },
                    Set { Ref::track(2), "level", -4.5 },
                    Set { Ref::track(3), "pan", -0.25 },
                    Set { Ref::track(3), "mute", true },
                    Set { Ref::group(1), "folded", true },
                    SetOutput { Ref::track(2), Ref::bus(5) },
                    SetSend { Ref::track(3), 4, -9.0, true },
                    SetSend { Ref::bus(5), 4, -12.0, false },
                    SetMeter { 8, Meter { 7, 8 } },
                    SetTempo { 7680, 96.5 },
                    SetKey { 0, Key { 2, *scaleCalled("dorian") } },
                    Set { Ref::project(), "name", std::string { "Night drive" } } },
                  person, "Shape it");
    Region notes;
    notes.length = 1920;
    notes.notes = { { 0, 240, 36, 1.0 }, { 960, 240, 38, 0.5 } };
    Region take;
    take.start = 960;
    take.recording = 7; // the recording added in the same step, after the notes' region:6
    take.offset = 100;
    take.frames = 4000;
    take.fadeOut = 200;
    take.reversed = true;
    history.apply({ AddRegion { 2, notes, -1 }, AddRecording { { 0, "Vocal take", "Vocal take 1.wav", 1, 44100.0, 5000 } }, AddRegion { 3, take, -1 },
                    Set { Ref::track(3), "armed", true }, Set { Ref::track(3), "input", std::int64_t { 2 } } },
                  person, "Regions");
    Clip loop;
    loop.scene = 9; // the scene added in the same step
    loop.content.length = 3840;
    loop.content.notes = { { 0, 240, 36, 1.0 } };
    Clip phrase;
    phrase.scene = 9;
    phrase.content.recording = 7;
    phrase.content.frames = 2000;
    phrase.content.fadeIn = 20;
    history.apply({ AddScene { { 0, "Intro" }, -1 }, AddScene { { 0, "Drop" }, 0 }, PutClip { 2, loop }, PutClip { 3, phrase },
                    Set { Ref::project(), "launch-quantize", std::int64_t { 1920 } } },
                  person, "Clips");
    // Grids on a track, a bus and the master (blocks 13 to 16), with cables, and an instrument's settings.
    history.apply({ Set { Ref::track(2), "instrument.outputs", 2.0 }, Set { Ref::track(2), "instrument.level", -3.0 },
                    AddBlock { Ref::track(2), { 0, "gain", { { "gain", -2.5 } } } }, AddBlock { Ref::track(2), { 0, "lfo", {} } },
                    Connect { Ref::track(2), { { 0, 1 }, { 13, 0 } } }, Connect { Ref::track(2), { { 13, 0 }, { 0, 0 } } },
                    Connect { Ref::track(2), { { 14, 0 }, { 13, 1 } } }, AddBlock { Ref::bus(4), { 0, "delay", { { "time", 375.0 } } } },
                    AddBlock { Ref::master(), { 0, "gain", {} } } },
                  person, "Grids");
    return history.project();
}

std::string written(const Operation& operation)
{
    return juce::JSON::toString(files::toJson(operation), true).toStdString();
}

} // namespace

TEST_CASE("A project saved and opened again is the same project", "[files]")
{
    TemporaryFolder temporary;
    Project project;
    History history { project };
    const auto made = fullProject(history);

    REQUIRE_FALSE(files::save(project, temporary.folder));
    CHECK(temporary.folder.getChildFile("project.json").existsAsFile());
    CHECK(temporary.folder.getChildFile("audio").isDirectory());

    const auto opened = files::open(temporary.folder);
    REQUIRE(std::holds_alternative<files::Opened>(opened));
    CHECK(std::get<files::Opened>(opened).project == made);
    CHECK(std::get<files::Opened>(opened).replayed == 0);
}

TEST_CASE("Changes since the last save come back from the journal after a crash", "[files]")
{
    TemporaryFolder temporary;
    Project project;
    History history { project };
    files::Journal journal { temporary.folder };
    history.listen([&](const Change& change) { journal.record(change); });

    fullProject(history);
    REQUIRE_FALSE(files::save(project, temporary.folder));
    CHECK_FALSE(temporary.folder.getChildFile("journal.jsonl").existsAsFile()); // saving empties it

    history.apply({ AddTrack { 0, TrackKind::instrument, 0, "Bass" } }, person, "Add bass");
    history.apply({ RemoveBus { 4 } }, person, "No reverb");
    history.undo();
    history.apply({ Set { Ref::track(2), "level", -1.0 } }, person, "Level", "knob");
    history.apply({ Set { Ref::track(2), "level", -2.0 } }, person, "Level", "knob");
    // ...and the app stops here without saving.

    const auto opened = files::open(temporary.folder);
    REQUIRE(std::holds_alternative<files::Opened>(opened));
    const auto& recovered = std::get<files::Opened>(opened);
    CHECK(recovered.replayed == 5);
    CHECK_FALSE(recovered.journalProblem);
    CHECK(recovered.project == project);
}

TEST_CASE("Every operation is written and read back the same", "[files]")
{
    const auto take = [] {
        Region region;
        region.id = 11;
        region.name = "Take";
        region.recording = 10;
        region.frames = 480;
        region.fadeIn = 10;
        return region;
    };
    Track track;
    track.id = 7;
    track.name = "Lead";
    track.strip.sends.push_back({ 4, -6.0, true });
    track.instrument = "test-kit";
    track.instrumentSettings = { { "outputs", 2.0 } };
    track.grid.blocks.push_back({ 13, "delay", { { "mix", 0.5 } } });
    track.grid.cables.push_back({ { 0, 1 }, { 13, 0 } });
    Group group;
    group.id = 8;
    group.name = "Keys";
    Bus bus;
    bus.id = 9;
    bus.name = "Echo";
    const auto clip = [](std::uint64_t id) {
        Clip made;
        made.id = id;
        made.scene = 13;
        made.content.name = "Loop";
        made.content.length = 960;
        made.content.notes = { { 0, 120, 40, 0.75 } };
        return made;
    };

    const std::vector<Operation> operations {
        AddTrack { 0, TrackKind::audio, 2, "Vox", "test-synth" }, RemoveTrack { 7 }, RestoreTrack { track, 1 }, MoveTrack { 7, 0 },
        AddGroup { 8, "Keys", 0 }, RemoveGroup { 8 }, RestoreGroup { group, 0 }, AddBus { 9, -1, "Echo" }, RemoveBus { 9 },
        RestoreBus { bus, 0 }, Set { Ref::track(7), "name", std::string { "Lead 2" } }, Set { Ref::master(), "level", -1.5 },
        Set { Ref::group(8), "folded", true }, Set { Ref::track(7), "colour", std::int64_t { 0x123456 } },
        SetOutput { Ref::track(7), Ref::bus(9) }, SetSend { Ref::bus(9), 4, -3.0, false }, RemoveSend { Ref::track(7), 4 },
        SetMeter { 4, Meter { 5, 4 } }, RemoveMeter { 4 }, SetTempo { 960, 140.0 }, RemoveTempo { 960 },
        SetKey { 1920, Key { 11, 13 } }, RemoveKey { 1920 }, AddRecording { { 10, "Take", "Take 1.wav", 2, 48000.0, 480 } },
        RemoveRecording { 10 }, AddRegion { 7, take(), 0 }, RemoveRegion { 11 }, ReplaceRegion { take() }, MoveRegion { 11, 960, 7 },
        SplitRegion { 11, 480, 12 }, AddScene { { 0, "Verse" }, 1 }, AddScene { { 13, "Chorus" }, -1 }, RemoveScene { 13 },
        MoveScene { 13, 0 }, PutClip { 7, clip(0) }, PutClip { 7, clip(14) }, RemoveClip { 14 },
        AddBlock { Ref::master(), { 0, "lfo", { { "rate", 0.5 } } } },
        AddBlock { Ref::bus(9), { 13, "delay", {} } }, RemoveBlock { 13 }, Connect { Ref::track(7), { { 0, 1 }, { 13, 0 } } },
        Disconnect { Ref::bus(9), { { 13, 0 }, { 0, 0 } } },
    };
    REQUIRE(operations.size() == std::variant_size_v<Operation> + 6);

    for (const auto& operation : operations)
    {
        const auto read = files::operationFromJson(files::toJson(operation));
        INFO(written(operation));
        INFO((std::holds_alternative<Error>(read) ? std::get<Error>(read).message : std::string {}));
        REQUIRE(std::holds_alternative<Operation>(read));
        CHECK(written(std::get<Operation>(read)) == written(operation));
    }

    // A set of a scene's or a clip's property names it as text.
    for (const auto& operation : std::vector<Operation> { Set { Ref::scene(13), "name", std::string { "Bridge" } }, Set { Ref::clip(14), "gain", -2.5 },
                                                          Set { Ref::project(), "launch-quantize", std::int64_t { 0 } } })
    {
        const auto read = files::operationFromJson(files::toJson(operation));
        REQUIRE(std::holds_alternative<Operation>(read));
        CHECK(std::get<Set>(std::get<Operation>(read)).target == std::get<Set>(operation).target);
        CHECK(written(std::get<Operation>(read)) == written(operation));
    }
}

TEST_CASE("A project saved before clips opens with no scenes, and launches waiting for the next bar", "[files][clips]")
{
    Project project;
    auto json = files::toJson(project);
    json.getDynamicObject()->removeProperty("scenes");
    json.getDynamicObject()->removeProperty("launchQuantize");
    const auto read = files::projectFromJson(json);
    REQUIRE(std::holds_alternative<Project>(read));
    CHECK(std::get<Project>(read).scenes.empty());
    CHECK(std::get<Project>(read).launchQuantize == 3840);
}

TEST_CASE("A clip in a scene that is not there is dropped on opening; two in one slot are refused", "[files][clips]")
{
    Project project;
    History history { project };
    Clip loop;
    loop.scene = 2;
    loop.content.length = 960;
    REQUIRE(history.apply({ AddTrack { 0, TrackKind::instrument, -1, "Keys", "test-synth" }, AddScene { {}, -1 }, PutClip { 1, loop } }, person, "Set up").ok);

    auto missing = project;
    missing.scenes.clear();
    auto read = files::projectFromJson(files::toJson(missing));
    REQUIRE(std::holds_alternative<Project>(read));
    CHECK(std::get<Project>(read).track(1)->clips.empty());

    auto twice = project;
    twice.tracks[0].clips.push_back(twice.tracks[0].clips[0]);
    twice.tracks[0].clips[1].id = 9;
    twice.nextId = 10;
    read = files::projectFromJson(files::toJson(twice));
    REQUIRE(std::holds_alternative<Error>(read));
    CHECK(std::get<Error>(read).message.find("two clips") != std::string::npos);
}

TEST_CASE("A file that is not a project, or from a newer CygnusX2, is refused with a reason", "[files]")
{
    TemporaryFolder temporary;
    REQUIRE(temporary.folder.createDirectory());
    const auto file = temporary.folder.getChildFile("project.json");

    file.replaceWithText("{\"format\":\"something else\"}");
    auto opened = files::open(temporary.folder);
    REQUIRE(std::holds_alternative<Error>(opened));
    CHECK(std::get<Error>(opened).code == "bad-file");

    Project project;
    auto json = files::toJson(project);
    json.getDynamicObject()->setProperty("version", files::formatVersion + 1);
    file.replaceWithText(juce::JSON::toString(json));
    opened = files::open(temporary.folder);
    REQUIRE(std::holds_alternative<Error>(opened));
    CHECK(std::get<Error>(opened).code == "newer");

    CHECK(std::get<Error>(files::open(temporary.folder.getChildFile("nowhere"))).code == "not-found");
}

TEST_CASE("A project whose busses feed each other is not opened", "[files]")
{
    Project project;
    project.busses = { Bus { 1, "A", 0, Strip { 0.0, 0.0, false, false, Ref::bus(2), {} } },
                       Bus { 2, "B", 0, Strip { 0.0, 0.0, false, false, Ref::bus(1), {} } } };
    project.nextId = 3;
    const auto read = files::projectFromJson(files::toJson(project));
    REQUIRE(std::holds_alternative<Error>(read));
    CHECK(std::get<Error>(read).message.find("comes back round") != std::string::npos);
}

TEST_CASE("Audio written to a WAV file reads back the same", "[files]")
{
    TemporaryFolder temporary;
    REQUIRE(temporary.folder.createDirectory());
    AudioData audio;
    audio.sampleRate = 44100.0;
    audio.channels = { std::vector<float>(1000), std::vector<float>(1000) };
    for (int i = 0; i < 1000; ++i)
    {
        audio.channels[0][static_cast<std::size_t>(i)] = static_cast<float>(i) / 1000.0f;
        audio.channels[1][static_cast<std::size_t>(i)] = -0.5f;
    }
    const auto file = temporary.folder.getChildFile(files::freeFileName(temporary.folder, "Test"));
    CHECK(file.getFileName() == "Test 1.wav");
    REQUIRE_FALSE(files::writeAudio(file, audio));
    CHECK(files::freeFileName(temporary.folder, "Test") == "Test 2.wav");

    const auto read = files::readAudio(file);
    REQUIRE(std::holds_alternative<std::shared_ptr<const AudioData>>(read));
    const auto& back = *std::get<std::shared_ptr<const AudioData>>(read);
    CHECK(back.sampleRate == 44100.0);
    CHECK(back.channels == audio.channels); // 32-bit float: every sample exactly
}
