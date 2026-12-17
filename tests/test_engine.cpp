#include "core/History.h"
#include "core/Log.h"
#include "engine/Engine.h"
#include "engine/Buffer.h"
#include "engine/Instrument.h"
#include "engine/Transport.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <cstdlib>
#include <new>

// Every allocation in this test program is counted while `counting` is on, to prove that playing allocates nothing.
namespace {
std::atomic<bool> counting { false };
std::atomic<std::size_t> allocations { 0 };
} // namespace

void* operator new(std::size_t size)
{
    if (counting.load(std::memory_order_relaxed))
        allocations.fetch_add(1, std::memory_order_relaxed);
    if (void* memory = std::malloc(size == 0 ? 1 : size))
        return memory;
    throw std::bad_alloc {};
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

using namespace cygnus;
using namespace cygnus::engine;

namespace {

constexpr double rate = 48000.0;
constexpr int block = 256;
const Author person = Author::person();

// A project, its history, and an engine that plays it, rendering into a buffer the length of the whole test.
struct Rig
{
    Project project;
    History history { project };
    Engine engine;
    std::map<std::uint64_t, std::shared_ptr<const AudioData>> audio;
    const float* const* inputs = nullptr; // what the interface's inputs give, if anything
    int inputCount = 0;

    Rig() { engine.prepare(rate, block); }

    AudioLookup lookup()
    {
        return [this](std::uint64_t id) -> std::shared_ptr<const AudioData> { return audio.contains(id) ? audio[id] : nullptr; };
    }

    void change(std::vector<Operation> operations)
    {
        REQUIRE(history.apply(std::move(operations), person, "Test").ok);
        engine.update(project, lookup());
        engine.tidy();
    }

    // Plays `count` blocks and returns them.
    Buffer play(int count)
    {
        Buffer out { 2, count * block };
        for (int b = 0; b < count; ++b)
        {
            float* channels[2] = { out.channel(0) + b * block, out.channel(1) + b * block };
            engine.process(inputs, inputCount, channels, 2, block);
        }
        engine.tidy();
        return out;
    }
};

float peak(const Buffer& buffer, int channel, int from = 0, int to = -1)
{
    float most = 0.0f;
    for (int i = from; i < (to < 0 ? buffer.samples() : to); ++i)
        most = std::max(most, std::abs(buffer.channel(channel)[i]));
    return most;
}

} // namespace

TEST_CASE("A track's instrument plays the notes it is given, and they end", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.play(1);
    rig.engine.note(1, 69, 1.0f, true);
    const auto held = rig.play(20);
    CHECK(peak(held, 0, 10 * block) > 0.05f);
    CHECK(peak(held, 1, 10 * block) > 0.05f);

    rig.engine.note(1, 69, 1.0f, false);
    const auto released = rig.play(100);
    CHECK(peak(released, 0, 90 * block) < 1e-4f);
}

TEST_CASE("Nothing on the audio thread allocates", "[engine]")
{
    Rig rig;
    rig.audio[5] = std::make_shared<AudioData>(AudioData { rate, { std::vector<float>(48000, 0.1f), std::vector<float>(48000, -0.1f) } });
    Region figure;
    figure.length = 3840;
    figure.notes = { { 0, 480, 60, 0.8 }, { 960, 480, 64, 0.8 }, { 1920, 2000, 67, 0.8 } };
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Drums", "test-kit" },
                 AddBus { 0, -1, "Room" }, AddTrack { 0, TrackKind::audio, -1, "Vocal", {} },
                 AddRecording { { 5, "Take", "Take 1.wav", 2, rate, 48000 } } });
    Region take;
    take.start = 480;
    take.recording = 5;
    take.frames = 48000;
    take.fadeIn = 1000;
    rig.change({ SetSend { Ref::track(1), 3, -6.0, false }, SetOutput { Ref::track(2), Ref::bus(3) }, SetMeter { 1, Meter { 7, 8 } },
                 AddRegion { 1, figure, -1 }, AddRegion { 4, take, -1 }, Set { Ref::track(4), "armed", true }, Set { Ref::track(4), "monitor", true },
                 Set { Ref::track(1), "armed", true } });
    // Clips in two scenes, launched while it plays, with a short quantize so the launches happen inside the test.
    Clip loop { 0, 0, figure };
    Clip phrase;
    phrase.content.recording = 5;
    phrase.content.frames = 12000;
    rig.change({ AddScene { { 9, "One" }, -1 }, AddScene { { 10, "Two" }, -1 }, Set { Ref::project(), "launch-quantize", std::int64_t { 480 } } });
    loop.scene = 9;
    phrase.scene = 9;
    rig.change({ PutClip { 1, loop }, PutClip { 4, phrase } }); // clip:11, clip:12
    loop.scene = 10;
    loop.content.length = 960;
    loop.content.notes = { { 0, 960, 72, 0.8 } };
    rig.change({ PutClip { 1, loop } }); // clip:13
    // Grids on a track (an LFO moving a gain into a delay: blocks 14 to 16), on the kit's second output, on the bus and on
    // the master. The regions above are 6 and 7; the scenes and clips 9 to 13.
    rig.change({ AddBlock { Ref::track(1), { 0, "gain", {} } }, AddBlock { Ref::track(1), { 0, "lfo", { { "rate", 5.0 } } } },
                 AddBlock { Ref::track(1), { 0, "delay", {} } } });
    rig.change({ Connect { Ref::track(1), { { 0, 0 }, { 14, 0 } } }, Connect { Ref::track(1), { { 15, 0 }, { 14, 1 } } },
                 Connect { Ref::track(1), { { 14, 0 }, { 16, 0 } } }, Connect { Ref::track(1), { { 16, 0 }, { 0, 0 } } },
                 AddBlock { Ref::track(2), { 17, "delay", {} } }, Connect { Ref::track(2), { { 0, 1 }, { 17, 0 } } },
                 Connect { Ref::track(2), { { 17, 0 }, { 0, 0 } } }, AddBlock { Ref::bus(3), { 0, "delay", {} } },
                 AddBlock { Ref::master(), { 0, "gain", { { "gain", -3.0 } } } } });
    Buffer in { 2, block };
    std::fill_n(in.channel(0), block, 0.01f);
    std::fill_n(in.channel(1), block, -0.01f);
    rig.inputs = in.data();
    rig.inputCount = 2;
    rig.play(2);

    Buffer out { 2, block };
    float* channels[2] = { out.channel(0), out.channel(1) };
    counting = true;
    allocations = 0;
    for (int b = 0; b < 300; ++b)
    {
        if (b % 10 == 0)
        {
            rig.engine.note(1, 60 + b % 24, 0.8f, true);
            rig.engine.note(2, 36 + (b / 10) % 4, 1.0f, true);
        }
        if (b % 10 == 5)
            rig.engine.note(1, 60 + (b - 5) % 24, 0.0f, false);
        if (b == 20)
        {
            rig.engine.setClick(true);
            rig.engine.setLoop(0, 3840, true);
            rig.engine.setRecording(true);
        }
        if (b == 200)
            rig.engine.locate(960);
        if (b == 250)
            rig.engine.setRecording(false);
        // Asking is the message thread's, and logs; only the audio thread's blocks are counted.
        if (b % 30 == 25)
        {
            counting = false;
            switch (b / 30)
            {
                case 0: rig.engine.launchScene(9); break;
                case 1: rig.engine.launchClip(1, 13); break;
                case 2: rig.engine.stopClip(4); break;
                case 3: rig.engine.launchScene(10); break;
                case 4: rig.engine.backToSong(0); break;
                case 5: rig.engine.launchClip(4, 12); break;
                case 6: rig.engine.stop(); break;
                case 7: rig.engine.launchClip(1, 11); break;
                default: rig.engine.launchScene(9); break;
            }
            counting = true;
        }
        rig.engine.process(rig.inputs, rig.inputCount, channels, 2, block);
    }
    counting = false;
    CHECK(allocations.load() == 0);
    CHECK(rig.engine.plays(1).what == TrackPlay::What::clip); // the launches did happen
}

TEST_CASE("Level, pan and mute shape what a track sends out", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.play(1);
    rig.engine.note(1, 69, 1.0f, true);
    const auto full = peak(rig.play(40), 0, 30 * block);

    rig.change({ Set { Ref::track(1), "level", -20.0 * std::log10(2.0) } });
    CHECK(peak(rig.play(20), 0, 10 * block) / full == Catch::Approx(0.5).epsilon(0.05));

    rig.change({ Set { Ref::track(1), "level", 0.0 }, Set { Ref::track(1), "pan", 1.0 } });
    const auto panned = rig.play(20);
    CHECK(peak(panned, 0, 10 * block) < 1e-6f);
    CHECK(peak(panned, 1, 10 * block) > 0.5f * full);

    rig.change({ Set { Ref::track(1), "mute", true } });
    CHECK(peak(rig.play(20), 1, 10 * block) < 1e-6f);
}

TEST_CASE("Busses carry what is routed and sent to them", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddBus { 0, -1, "Bus" } });
    rig.change({ SetOutput { Ref::track(1), Ref::bus(2) }, Set { Ref::bus(2), "level", silentDb } });
    rig.play(1);
    rig.engine.note(1, 69, 1.0f, true);
    CHECK(peak(rig.play(20), 0, 10 * block) < 1e-6f); // the bus is silent, so the track is too

    // A send before the fader reaches the bus even with the track's fader down.
    rig.change({ SetOutput { Ref::track(1), Ref::master() }, Set { Ref::bus(2), "level", 0.0 }, Set { Ref::track(1), "level", silentDb },
                 SetSend { Ref::track(1), 2, 0.0, true } });
    CHECK(peak(rig.play(20), 0, 10 * block) > 0.05f);

    // After the fader, it does not.
    rig.change({ SetSend { Ref::track(1), 2, 0.0, false } });
    CHECK(peak(rig.play(20), 0, 10 * block) < 1e-6f);
}

TEST_CASE("A soloed track silences the others", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "One", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Two", "test-synth" } });
    rig.change({ Set { Ref::track(1), "solo", true } });
    rig.play(1);
    rig.engine.note(2, 69, 1.0f, true);
    CHECK(peak(rig.play(20), 0, 10 * block) < 1e-6f);
}

TEST_CASE("A change to the project does not cut a sounding note", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.play(1);
    rig.engine.note(1, 69, 1.0f, true);
    rig.play(20);
    rig.change({ Set { Ref::track(1), "name", std::string { "Renamed" } } });
    CHECK(peak(rig.play(4), 0) > 0.05f);
}

TEST_CASE("An unknown instrument is reported, and plays nothing", "[engine]")
{
    Rig rig;
    REQUIRE(rig.history.apply({ AddTrack { 0, TrackKind::instrument, -1, "Odd", "no-such-thing" } }, person, "Test").ok);
    const auto problems = rig.engine.update(rig.project);
    REQUIRE(problems.size() == 1);
    CHECK(problems[0].find("no-such-thing") != std::string::npos);
}

TEST_CASE("The transport moves by the tempo, loops, and goes back where it started", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack {} });
    rig.play(1);
    rig.engine.locate(480);
    rig.engine.play();
    rig.play(static_cast<int>(rate) / block); // 187 blocks, just under a second
    const auto moved = rig.engine.readout().ticks - 480.0;
    CHECK(moved == Catch::Approx(187.0 * block / rate * 1920.0)); // 120 beats a minute: 1920 ticks a second

    // A loop catches the playhead only from inside it, so move it there.
    rig.engine.setLoop(0, 960, true);
    rig.engine.locate(100);
    rig.play(400);
    CHECK(rig.engine.readout().ticks < 960.0);

    rig.engine.stop();
    rig.play(1);
    CHECK(rig.engine.readout().ticks == 480.0);
    CHECK_FALSE(rig.engine.readout().playing);
}

TEST_CASE("The click ticks on every beat of the meter", "[engine]")
{
    Rig rig;
    rig.change({ AddTrack {} });
    rig.play(1);
    rig.engine.setClick(true);
    rig.engine.play();
    const auto quarter = rig.play(static_cast<int>(rate) / block + 1);
    CHECK(peak(quarter, 0, 0, 200) > 0.1f);         // beat 1, at once
    CHECK(peak(quarter, 0, 12000, 12200) < 1e-6f);  // nothing between
    CHECK(peak(quarter, 0, 24000, 24300) > 0.1f);   // beat 2, half a second later

    // In 6/8 a beat is an eighth note: a quarter of a second at this tempo.
    rig.change({ SetMeter { 0, Meter { 6, 8 } } });
    rig.engine.stop();
    rig.engine.locate(0);
    rig.engine.play();
    const auto eighths = rig.play(static_cast<int>(rate) / block);
    CHECK(peak(eighths, 0, 12000, 12300) > 0.1f);
}

TEST_CASE("Splitting a block at the loop's end", "[engine]")
{
    Transport transport;
    transport.setSampleRate(rate);
    const TempoMap tempos;
    transport.setLoop(0.0, 480.0, true);
    transport.locate(400.0);
    transport.play();
    std::array<Stretch, 8> stretches {};
    // 0.04 ticks a sample: 2000 samples reach the loop's end, the rest start again from 0.
    const auto count = transport.advance(4096, tempos, stretches);
    REQUIRE(count == 2);
    CHECK(stretches[0].samples == 2000);
    CHECK(stretches[0].to == 480.0);
    CHECK(stretches[1].offset == 2000);
    CHECK(stretches[1].from == Catch::Approx(0.0).margin(1e-9));
}

TEST_CASE("A track's grid comes from the project, and its settings move without a rebuild", "[engine][grid]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.engine.note(1, 69, 1.0f, true);
    const auto open = peak(rig.play(20), 0, 10 * block);
    REQUIRE(open > 0.05f);

    // A gain at its lowest silences the track once cables carry the sound.
    rig.change({ AddBlock { Ref::track(1), { 0, "gain", { { "gain", -120.0 } } } } });
    CHECK(peak(rig.play(4), 0) == Catch::Approx(open).margin(0.02)); // no cables: still straight through
    rig.change({ Connect { Ref::track(1), { { 0, 0 }, { 2, 0 } } }, Connect { Ref::track(1), { { 2, 0 }, { 0, 0 } } } });
    CHECK(peak(rig.play(4), 0, block) == 0.0f);

    // Setting the gain back keeps the note that sounds: the instrument and its grid were not built again.
    rig.change({ Set { Ref::block(2), "gain", 0.0 } });
    CHECK(peak(rig.play(4), 0, block) == Catch::Approx(open).margin(0.02));
    rig.change({ Set { Ref::track(1), "instrument.level", -6.0 } });
    CHECK(peak(rig.play(4), 0, block) == Catch::Approx(open / 2.0f).margin(0.02));
}

TEST_CASE("A bus's and the master's grids shape what reaches them", "[engine][grid]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddBus { 0, -1, "Room" } });
    rig.change({ SetOutput { Ref::track(1), Ref::bus(2) } });
    rig.engine.note(1, 69, 1.0f, true);
    const auto open = peak(rig.play(20), 0, 10 * block);
    REQUIRE(open > 0.05f);

    rig.change({ AddBlock { Ref::bus(2), { 0, "gain", { { "gain", -6.0 } } } } });
    rig.change({ Connect { Ref::bus(2), { { 0, 0 }, { 3, 0 } } }, Connect { Ref::bus(2), { { 3, 0 }, { 0, 0 } } } });
    CHECK(peak(rig.play(4), 0, block) == Catch::Approx(open / 2.0f).margin(0.02));

    rig.change({ AddBlock { Ref::master(), { 0, "gain", { { "gain", -120.0 } } } } });
    rig.change({ Connect { Ref::master(), { { 0, 0 }, { 4, 0 } } }, Connect { Ref::master(), { { 4, 0 }, { 0, 0 } } } });
    CHECK(peak(rig.play(4), 0, block) == 0.0f);
}

TEST_CASE("A kit with fewer outputs plays its pads round them", "[engine][grid]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Drums", "test-kit" } });
    rig.change({ Set { Ref::track(1), "instrument.outputs", 2.0 } });
    // Only the second output (snare, and the clap round again) goes out.
    rig.change({ AddBlock { Ref::track(1), { 0, "gain", {} } } });
    rig.change({ Connect { Ref::track(1), { { 0, 1 }, { 2, 0 } } }, Connect { Ref::track(1), { { 2, 0 }, { 0, 0 } } } });
    rig.engine.note(1, 36, 1.0f, true); // the kick, on the first output
    CHECK(peak(rig.play(8), 0) == 0.0f);
    rig.engine.note(1, 39, 1.0f, true); // the clap, the fourth pad, on the second output
    CHECK(peak(rig.play(8), 0) > 0.01f);
}

TEST_CASE("A drum kit's pads come out of their own outputs", "[engine]")
{
    auto kit = makeInstrument("test-kit");
    REQUIRE(kit);
    REQUIRE(kit->outputs().size() == 4);
    kit->prepare(rate, block);
    Buffer out { kit->channelCount(), block };
    const Note snare { 0, 38, 1.0f, true };
    kit->render({ &snare, 1 }, out.data(), block);
    CHECK(peak(out, 0) == 0.0f);
    CHECK(peak(out, 2) > 0.01f);
    CHECK(peak(out, 3) > 0.01f);
    CHECK(peak(out, 4) == 0.0f);
}

namespace {

// A track with a recording of 4800 frames at 48 kHz holding two clicks: 1 at frame 0, and 0.5 at frame 100.
Region clicks(Rig& rig, Ticks start)
{
    auto audio = std::make_shared<AudioData>();
    audio->sampleRate = rate;
    audio->channels = { std::vector<float>(4800, 0.0f) };
    audio->channels[0][0] = 1.0f;
    audio->channels[0][100] = 0.5f;
    rig.audio[2] = audio;
    rig.change({ AddTrack { 0, TrackKind::audio, -1, "Audio", {} }, AddRecording { { 2, "Clicks", "Clicks 1.wav", 1, rate, 4800 } } });
    Region region;
    region.start = start;
    region.recording = 2;
    region.frames = 4800;
    return region;
}

} // namespace

TEST_CASE("An audio region plays its recording from where it starts on the time line", "[engine][audio]")
{
    Rig rig;
    auto region = clicks(rig, 960); // half a second in, at 120 beats a minute
    rig.change({ AddRegion { 1, region, -1 } });
    rig.engine.play();
    const auto out = rig.play(200);
    CHECK(peak(out, 0, 0, 24000) == 0.0f);
    CHECK(out.channel(0)[24000] == Catch::Approx(1.0f));
    CHECK(out.channel(1)[24000] == Catch::Approx(1.0f)); // a mono recording plays on both sides
    CHECK(out.channel(0)[24100] == Catch::Approx(0.5f));
}

TEST_CASE("A region's gain, fade and direction change what it plays", "[engine][audio]")
{
    Rig rig;
    auto region = clicks(rig, 960);
    region.gainDb = -20.0 * std::log10(2.0);
    region.reversed = true;
    rig.change({ AddRegion { 1, region, -1 } });
    rig.engine.play();
    auto out = rig.play(200);
    // Backwards, frame 100 comes 4699 samples in and frame 0 last; both at half the gain.
    CHECK(out.channel(0)[24000 + 4699] == Catch::Approx(0.25f).epsilon(0.01));
    CHECK(out.channel(0)[24000 + 4799] == Catch::Approx(0.5f).epsilon(0.01));

    rig.change({ Set { Ref::region(3), "reversed", false }, Set { Ref::region(3), "gain", 0.0 }, Set { Ref::region(3), "fade-in", std::int64_t { 200 } } });
    rig.engine.stop();
    rig.engine.locate(0);
    rig.engine.play();
    out = rig.play(200);
    CHECK(out.channel(0)[24000] == Catch::Approx(0.0f).margin(1e-6));   // the start of the fade
    CHECK(out.channel(0)[24100] == Catch::Approx(0.25f).epsilon(0.01)); // halfway through it
}

TEST_CASE("A region's notes start on the sample where they fall, and end", "[engine][audio]")
{
    Rig rig;
    Region figure;
    figure.start = 960;
    figure.length = 1920;
    figure.notes = { { 0, 480, 69, 1.0 } }; // a quarter of a second
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.change({ AddRegion { 1, figure, -1 } });
    rig.engine.play();
    const auto out = rig.play(260);
    CHECK(peak(out, 0, 0, 24000) == 0.0f);
    CHECK(peak(out, 0, 24000, 24600) > 0.01f);
    CHECK(peak(out, 0, 24000 + 12000 + 12500, 24000 + 12000 + 14000) < 1e-4f); // released, and its release over
}

TEST_CASE("Stopping ends the notes regions started", "[engine][audio]")
{
    Rig rig;
    Region held;
    held.length = 4 * 3840;
    held.notes = { { 0, 4 * 3840, 69, 1.0 } };
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.change({ AddRegion { 1, held, -1 } });
    rig.engine.play();
    CHECK(peak(rig.play(100), 0, 90 * block) > 0.01f);
    rig.engine.stop();
    CHECK(peak(rig.play(100), 0, 80 * block) < 1e-4f);
}

TEST_CASE("Recording captures the inputs from where it starts", "[engine][audio]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::audio, -1, "Audio", {} } });
    rig.change({ Set { Ref::track(1), "armed", true } });
    Buffer in { 2, block };
    for (int i = 0; i < block; ++i)
    {
        in.channel(0)[i] = static_cast<float>(i) / block;
        in.channel(1)[i] = -1.0f;
    }
    rig.inputs = in.data();
    rig.inputCount = 2;
    rig.play(1);
    rig.engine.locate(960);
    rig.engine.setRecording(true);
    rig.play(10);
    rig.engine.setRecording(false);
    rig.play(1);

    const auto events = rig.engine.recordEvents();
    REQUIRE(events.size() == 2);
    CHECK(events[0].started);
    CHECK(events[0].ticks == 960.0);
    CHECK(events[0].channels == 2);
    CHECK_FALSE(events[1].started);
    CHECK(events[1].frames - events[0].frames == 10 * block);

    std::vector<float> captured(static_cast<std::size_t>(20 * block * 2));
    CHECK(rig.engine.readCapture(captured.data(), 20 * block, 2) == 10 * block);
    CHECK(captured[2 * 3] == Catch::Approx(3.0f / block)); // frame 3, left
    CHECK(captured[2 * 3 + 1] == -1.0f);                    // frame 3, right
}

TEST_CASE("Notes played to an armed instrument track are recorded where they were played", "[engine][audio]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.change({ Set { Ref::track(1), "armed", true } });
    rig.play(1);
    rig.engine.setRecording(true);
    rig.play(10);
    rig.engine.note(1, 64, 0.9f, true);
    rig.play(10);
    rig.engine.note(1, 64, 0.0f, false);
    rig.play(1);
    const auto notes = rig.engine.recordedNotes();
    REQUIRE(notes.size() == 2);
    CHECK(notes[0].on);
    CHECK(notes[0].number == 64);
    CHECK(notes[0].ticks == Catch::Approx(10.0 * block / rate * 1920.0));
    CHECK_FALSE(notes[1].on);
    CHECK(notes[1].ticks > notes[0].ticks);
}

TEST_CASE("A bounce renders one track alone", "[engine][audio]")
{
    Rig rig;
    Region figure;
    figure.length = 1920;
    figure.notes = { { 0, 480, 69, 1.0 } };
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Other", "test-synth" } });
    rig.change({ AddRegion { 1, figure, -1 }, AddRegion { 2, figure, -1 } });
    const auto lead = renderTrack(rig.project, rig.lookup(), 1, 0, 1.0, rate);
    REQUIRE(lead.frames() == 48000);
    CHECK(*std::max_element(lead.channels[0].begin(), lead.channels[0].end()) > 0.01f);

    rig.change({ Set { Ref::track(1), "mute", true } });
    const auto muted = renderTrack(rig.project, rig.lookup(), 1, 0, 1.0, rate);
    CHECK(*std::max_element(muted.channels[0].begin(), muted.channels[0].end()) == 0.0f);
}

TEST_CASE("A bounce leaves out the silence between stretches where a track sounds", "[engine][audio]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    Region early, near, late;
    early.length = 3840;         // two seconds
    near.start = 3840 + 960;     // half a second after it: what rings on would run into it, so they join
    near.length = 960;
    late.start = 71 * 1920;      // 71 seconds in
    late.length = 3840;
    rig.change({ AddRegion { 1, late, -1 }, AddRegion { 1, early, -1 }, AddRegion { 1, near, -1 } });

    const auto spans = soundingSpans(rig.project, 1, 2.0);
    REQUIRE(spans.size() == 2);
    CHECK(spans[0].from == 0);
    CHECK(spans[0].to == 3840 + 960 + 960);
    CHECK(spans[1].from == 71 * 1920);
    CHECK(spans[1].to == 71 * 1920 + 3840);
    CHECK(soundingSpans(rig.project, 99, 2.0).empty());
}

namespace {

// The same samples in two buffers: how many differ.
int differences(const Buffer& a, int fromA, const Buffer& b, int fromB, int count)
{
    int differ = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < count; ++i)
            differ += a.channel(c)[fromA + i] != b.channel(c)[fromB + i] ? 1 : 0;
    return differ;
}

// A bar of 4/4 at 120 beats a minute and 48 kHz: two seconds, 375 blocks.
constexpr int bar = 96000;
constexpr int barBlocks = bar / block;

// A synth (track:1) and a scene (scene:2), with a clip of `content` there (clip:3).
void withClip(Rig& rig, const Region& content)
{
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddScene { {}, -1 } });
    rig.change({ PutClip { 1, Clip { 0, 2, content } } });
}

Region heldFor(Ticks length, int number = 69)
{
    Region held;
    held.length = length;
    held.notes = { { 0, length, number, 1.0 } };
    return held;
}

} // namespace

TEST_CASE("A launched clip waits for the next bar, and its notes land on the samples a region's would", "[engine][clips]")
{
    Region figure;
    figure.length = 3840;
    figure.notes = { { 0, 480, 69, 1.0 }, { 1000, 300, 72, 0.7 } };

    // The figure as a region at bar 2...
    Rig song;
    song.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    auto atBar2 = figure;
    atBar2.start = 3840;
    song.change({ AddRegion { 1, atBar2, -1 } });
    song.engine.play();
    const auto fromSong = song.play(barBlocks + 25);

    // ...and as a clip launched a moment after play starts.
    Rig live;
    withClip(live, figure);
    live.engine.play();
    live.play(1);
    live.engine.launchClip(1, 3);
    live.play(1);
    const auto waiting = live.engine.plays(1);
    CHECK(waiting.what == TrackPlay::What::song);
    CHECK(waiting.waiting);
    CHECK(waiting.nextClip == 3);
    const auto rest = live.play(barBlocks + 23);
    CHECK(live.engine.plays(1).what == TrackPlay::What::clip);
    CHECK(live.engine.plays(1).clip == 3);

    // The synth's first sample of a note is 0, so a note on sample 96000 leaves everything to 96000 silent, and not 96001.
    CHECK(peak(rest, 0, 0, bar + 1 - 2 * block) == 0.0f);
    CHECK(rest.channel(0)[bar + 1 - 2 * block] != 0.0f);
    CHECK(differences(fromSong, 2 * block, rest, 0, rest.samples()) == 0);
}

TEST_CASE("An audio clip starts on the bar's first sample, and loops by its length in time", "[engine][clips]")
{
    Rig rig;
    auto region = clicks(rig, 0); // track:1, recording:2: 1 at frame 0 and 0.5 at frame 100, 4800 frames long
    rig.change({ AddScene { {}, -1 } }); // scene:3
    rig.change({ PutClip { 1, Clip { 0, 3, region } } }); // clip:4
    rig.engine.play();
    rig.play(1);
    rig.engine.launchClip(1, 4);
    const auto out = rig.play(barBlocks + 40);
    const auto at = [&](int sample) { return out.channel(0)[sample - block]; };
    CHECK(peak(out, 0, 0, bar - block) == 0.0f);
    CHECK(at(bar) == Catch::Approx(1.0f));
    CHECK(at(bar + 100) == Catch::Approx(0.5f));
    CHECK(at(bar + 4800) == Catch::Approx(1.0f)); // a tenth of a second later, round again
    CHECK(at(bar + 2 * 4800 + 100) == Catch::Approx(0.5f));
    CHECK(at(bar + 4799) == 0.0f);
}

TEST_CASE("A clip launched while stopped starts the transport, plays at once, and loops every its length", "[engine][clips]")
{
    Rig rig;
    Region figure;
    figure.length = 1920; // a second
    figure.notes = { { 0, 240, 69, 1.0 } };
    withClip(rig, figure);
    rig.play(1);
    rig.engine.launchClip(1, 3);
    const auto out = rig.play(400);
    CHECK(rig.engine.readout().playing);
    CHECK(peak(out, 0, 0, 2000) > 0.01f);                // at once
    CHECK(peak(out, 0, 40000, 48001) < 1e-4f);           // the note and its release over, until...
    CHECK(out.channel(0)[48001] != 0.0f);                // ...round again, a second later
    CHECK(peak(out, 0, 96000 - 6000, 96001) < 1e-4f);
    CHECK(out.channel(0)[96001] != 0.0f);
}

TEST_CASE("A scene launches every clip in its row; tracks with none there play on", "[engine][clips]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "One", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Two", "test-synth" },
                 AddTrack { 0, TrackKind::instrument, -1, "Three", "test-synth" }, AddScene { {}, -1 }, AddScene { {}, -1 } }); // scene:4, scene:5
    rig.change({ PutClip { 2, Clip { 0, 4, heldFor(3840) } }, PutClip { 3, Clip { 0, 5, heldFor(3840) } } }); // clip:6, clip:7
    rig.change({ Set { Ref::project(), "launch-quantize", std::int64_t { 0 } } });
    rig.engine.play();
    rig.play(1);
    rig.engine.launchClip(3, 7);
    rig.play(2);
    rig.engine.launchScene(4);
    rig.play(2);
    CHECK(rig.engine.plays(1).what == TrackPlay::What::song);
    CHECK(rig.engine.plays(2).clip == 6);
    CHECK(rig.engine.plays(3).clip == 7); // nothing of its own in scene 4, so it plays on

    rig.engine.backToSong(0);
    rig.play(2);
    for (std::uint64_t track = 1; track <= 3; ++track)
        CHECK(rig.engine.plays(track).what == TrackPlay::What::song);
}

TEST_CASE("A stopped track is silent until it goes back to the song", "[engine][clips]")
{
    Rig rig;
    Region bars; // a note at the start of each of eight bars
    bars.length = 8 * 3840;
    for (Ticks at = 0; at < bars.length; at += 3840)
        bars.notes.push_back({ at, 3000, 69, 1.0 });
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    rig.change({ AddRegion { 1, bars, -1 } });
    rig.engine.play();
    CHECK(peak(rig.play(10), 0) > 0.01f);

    rig.engine.stopClip(1); // at bar 2
    const auto stopped = rig.play(2 * barBlocks - 20); // to 10 blocks before bar 3
    CHECK(rig.engine.plays(1).what == TrackPlay::What::stopped);
    CHECK(peak(stopped, 0, barBlocks * block, (2 * barBlocks - 30) * block) < 1e-4f); // bar 2's note does not sound

    rig.engine.backToSong(1); // at bar 3, whose note sounds
    const auto back = rig.play(40);
    CHECK(rig.engine.plays(1).what == TrackPlay::What::song);
    CHECK(peak(back, 0, 0, 10 * block) < 1e-4f);
    CHECK(peak(back, 0, 20 * block, 40 * block) > 0.01f);
}

TEST_CASE("A clip's notes end when it stops or another clip takes its place", "[engine][clips]")
{
    Rig rig;
    withClip(rig, heldFor(4 * 3840)); // one note held through the whole clip
    Region empty;
    empty.length = 3840;
    rig.change({ AddScene { {}, -1 } }); // scene:4
    rig.change({ PutClip { 1, Clip { 0, 4, empty } } }); // clip:5
    rig.engine.launchClip(1, 3);
    CHECK(peak(rig.play(100), 0, 90 * block) > 0.01f);

    rig.engine.launchClip(1, 5); // at bar 2: the held note would ring on if it were not ended
    const auto replaced = rig.play(barBlocks);
    CHECK(rig.engine.plays(1).clip == 5);
    CHECK(peak(replaced, 0, replaced.samples() - 20 * block) < 1e-4f);

    rig.engine.launchClip(1, 3);
    rig.play(barBlocks);
    rig.engine.stopClip(1);
    const auto stopped = rig.play(barBlocks);
    CHECK(peak(stopped, 0, stopped.samples() - 20 * block) < 1e-4f);
}

TEST_CASE("A launch waiting is not held back by a loop shorter than the quantize", "[engine][clips]")
{
    Rig rig;
    withClip(rig, heldFor(3840));
    rig.engine.setLoop(0, 1920, true);
    rig.engine.play();
    rig.play(1);
    rig.engine.launchClip(1, 3); // waits for bar 2, which the loop never reaches: it happens where the loop goes round
    rig.play(150);
    CHECK(rig.engine.plays(1).what == TrackPlay::What::song);
    rig.play(50);
    CHECK(rig.engine.plays(1).clip == 3);
}

TEST_CASE("A clip that leaves the project sends its track back to the song", "[engine][clips]")
{
    Rig rig;
    withClip(rig, heldFor(3840));
    rig.engine.launchClip(1, 3);
    rig.play(2);
    REQUIRE(rig.engine.plays(1).clip == 3);
    rig.change({ RemoveClip { 3 } });
    rig.play(2);
    CHECK(rig.engine.plays(1).what == TrackPlay::What::song);
    CHECK(peak(rig.play(100), 0, 80 * block) < 1e-4f); // and its note ended
}

TEST_CASE("A note taken out mid-note ends at once, from a clip or from the song", "[engine][clips]")
{
    Rig live;
    withClip(live, heldFor(3840));
    live.engine.launchClip(1, 3);
    REQUIRE(peak(live.play(100), 0, 90 * block) > 0.01f);
    Region empty;
    empty.length = 3840;
    live.change({ PutClip { 1, Clip { 3, 2, empty } } }); // the same clip, its note gone
    CHECK(live.engine.plays(1).clip == 3);
    CHECK(peak(live.play(2 * barBlocks), 0, 100 * block) < 1e-4f);

    Rig song;
    song.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    song.change({ AddRegion { 1, heldFor(4 * 3840), -1 } }); // region:2
    song.engine.play();
    REQUIRE(peak(song.play(100), 0, 90 * block) > 0.01f);
    song.change({ RemoveRegion { 2 } });
    CHECK(peak(song.play(300), 0, 100 * block) < 1e-4f);
}

TEST_CASE("Launches are logged when asked for, and what each track plays when it changes", "[engine][clips]")
{
    auto sink = std::make_shared<log::MemorySink>();
    log::use(sink);
    Rig rig;
    withClip(rig, heldFor(3840));
    rig.engine.launchClip(1, 3);
    rig.play(2);
    rig.engine.tidy();
    log::use(nullptr);
    CHECK(sink->has("live", "launch_asked"));
    const auto entries = sink->entries();
    const auto plays = std::find_if(entries.begin(), entries.end(), [](const log::Entry& entry) { return entry.event == "track_plays"; });
    REQUIRE(plays != entries.end());
    CHECK(std::get<std::string>(plays->fields[1].value) == "clip:3");
}

TEST_CASE("Settings out of range in a file play as their standard", "[engine][grid]")
{
    Rig rig;
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Kit", "test-kit" }, AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" } });
    // Edits are refused outside the range, but a file is not checked: as if one were read with these.
    auto read = rig.project;
    read.tracks[0].instrumentSettings = { { "outputs", 0.0 }, { "level", 99.0 } };
    read.tracks[1].instrumentSettings = { { "attack", -5.0 }, { "release", -1.0 } };
    rig.engine.update(read, rig.lookup());
    rig.engine.tidy();
    rig.engine.note(1, 36, 1.0f, true);
    rig.engine.note(2, 69, 1.0f, true);
    const auto out = rig.play(40);
    const auto loudest = peak(out, 0);
    CHECK(std::isfinite(loudest));
    CHECK(loudest > 0.01f);
    CHECK(loudest < 2.0f);
}

TEST_CASE("A region plays no further than the audio loaded for it", "[engine][audio]")
{
    Rig rig;
    rig.audio[2] = std::make_shared<AudioData>(AudioData { rate, { std::vector<float>(1000, 0.5f) } });
    rig.change({ AddTrack { 0, TrackKind::audio, -1, "Audio", {} }, AddRecording { { 2, "Short", "Short.wav", 1, rate, 48000 } } });
    Region region;
    region.recording = 2;
    region.frames = 48000; // what the project says, though the file holds 1000
    REQUIRE(rig.history.apply({ AddRegion { 1, region, -1 } }, person, "Test").ok);
    const auto problems = rig.engine.update(rig.project, rig.lookup());
    rig.engine.tidy();
    CHECK(std::any_of(problems.begin(), problems.end(), [](const std::string& problem) { return problem.find("past the end") != std::string::npos; }));
    rig.engine.play();
    const auto out = rig.play(10);
    CHECK(peak(out, 0, 0, 1000) > 0.4f);
    CHECK(peak(out, 0, 1000) == 0.0f);
}
