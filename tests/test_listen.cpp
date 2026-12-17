#include "agent_rig.h"

#include "agent/Listen.h"
#include "engine/Render.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace cygnus;
using namespace cygnus::agent;
using Catch::Approx;

namespace {

AudioData sine(double hz, double seconds, int channels, double amplitude = 1.0)
{
    AudioData audio;
    audio.sampleRate = 48000.0;
    const auto frames = static_cast<std::size_t>(seconds * audio.sampleRate);
    audio.channels.assign(static_cast<std::size_t>(channels), std::vector<float>(frames));
    for (std::size_t i = 0; i < frames; ++i)
    {
        const auto value = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * hz * static_cast<double>(i) / audio.sampleRate));
        for (auto& channel : audio.channels)
            channel[i] = value;
    }
    return audio;
}

const Band& loudest(const Hearing& hearing)
{
    return *std::max_element(hearing.bands.begin(), hearing.bands.end(), [](const Band& a, const Band& b) { return a.percent < b.percent; });
}

} // namespace

TEST_CASE("Hearing a full-scale 1 kHz sine: its peak, RMS, loudness, start and end", "[agent][listen]")
{
    const auto hearing = hear(sine(1000.0, 2.0, 1));
    REQUIRE(hearing.peakDb.size() == 1);
    CHECK(hearing.peakDb[0] == Approx(0.0).margin(0.05));
    CHECK(hearing.rmsDb[0] == Approx(-3.01).margin(0.05));
    // BS.1770's own check: a 0 dBFS 1 kHz sine in one channel reads -3.01 LUFS.
    REQUIRE(hearing.loudness);
    CHECK(*hearing.loudness == Approx(-3.01).margin(0.1));
    CHECK_FALSE(hearing.silent);
    REQUIRE(hearing.start);
    CHECK(*hearing.start < 0.001);
    CHECK(*hearing.end == Approx(2.0).margin(0.001));
}

TEST_CASE("A sine's energy lands in its band, at its level", "[agent][listen]")
{
    // 1500 Hz falls on a bin, well inside upper-mid (1 to 2.5 kHz).
    const auto hearing = hear(sine(1500.0, 2.0, 1));
    CHECK(loudest(hearing).name == "upper-mid");
    CHECK(loudest(hearing).percent > 99.0);
    CHECK(loudest(hearing).db == Approx(-3.0).margin(0.2));
}

TEST_CASE("Hearing a quiet low sine in stereo, and silence", "[agent][listen]")
{
    const auto low = hear(sine(100.0, 1.0, 2, 0.1));
    CHECK(low.peakDb.size() == 2);
    CHECK(low.peakDb[1] == Approx(-20.0).margin(0.1));
    CHECK(loudest(low).name == "bass");

    AudioData nothing;
    nothing.channels.assign(2, std::vector<float>(48000, 0.0f));
    const auto quiet = hear(nothing);
    CHECK(quiet.silent);
    CHECK_FALSE(quiet.loudness);
    CHECK_FALSE(quiet.start);
    CHECK(quiet.peakDb[0] == Hearing::floorDb);
    CHECK(quiet.bands.size() == 8);
}

TEST_CASE("renderMix plays the whole mix offline; an empty project is silent", "[agent][listen][engine]")
{
    const auto project = testing::exampleProject();
    const auto mix = engine::renderMix(project, {}, 0, 1.0, 48000.0);
    REQUIRE(mix.channels.size() == 2);
    CHECK(mix.frames() == 48000);
    const auto heard = hear(mix);
    CHECK_FALSE(heard.silent);

    // The synth is the only thing that sounds, so the mix is what it plays alone.
    const auto alone = engine::renderTrack(project, {}, 1, 0, 1.0, 48000.0);
    CHECK(hear(alone).peakDb[0] == Approx(heard.peakDb[0]).margin(0.01));

    CHECK(hear(engine::renderMix(Project {}, {}, 0, 0.5, 48000.0)).silent);

    // Muting the synth's track silences the mix.
    auto muted = project;
    muted.tracks[0].strip.mute = true;
    CHECK(hear(engine::renderMix(muted, {}, 0, 1.0, 48000.0)).silent);
}
