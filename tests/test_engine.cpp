#include "core/History.h"
#include "engine/Engine.h"
#include "engine/Buffer.h"
#include "engine/Instrument.h"
#include "engine/Transport.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <cmath>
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

    Rig() { engine.prepare(rate, block); }

    void change(std::vector<Operation> operations)
    {
        REQUIRE(history.apply(std::move(operations), person, "Test").ok);
        engine.update(project);
        engine.tidy();
    }

    // Plays `count` blocks and returns them.
    Buffer play(int count)
    {
        Buffer out { 2, count * block };
        for (int b = 0; b < count; ++b)
        {
            float* channels[2] = { out.channel(0) + b * block, out.channel(1) + b * block };
            engine.process(channels, 2, block);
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
    rig.change({ AddTrack { 0, TrackKind::instrument, -1, "Lead", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Drums", "test-kit" },
                 AddBus { 0, -1, "Room" } });
    rig.change({ SetSend { Ref::track(1), 3, -6.0, false }, SetOutput { Ref::track(2), Ref::bus(3) }, SetMeter { 1, Meter { 7, 8 } } });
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
            rig.engine.play();
        }
        if (b == 200)
            rig.engine.locate(960);
        rig.engine.process(channels, 2, block);
    }
    counting = false;
    CHECK(allocations.load() == 0);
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
