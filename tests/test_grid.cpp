#include "engine/Grid.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

using namespace cygnus::engine;

namespace {

constexpr double rate = 48000.0;
constexpr int block = 512;

std::unique_ptr<Grid> build(const GridSpec& spec, std::vector<Port> points)
{
    auto built = Grid::build(spec, std::move(points), rate, block);
    if (const auto* problem = std::get_if<std::string>(&built))
        FAIL(*problem);
    return std::move(std::get<std::unique_ptr<Grid>>(built));
}

std::string refusal(const GridSpec& spec, std::vector<Port> points)
{
    auto built = Grid::build(spec, std::move(points), rate, block);
    REQUIRE(std::holds_alternative<std::string>(built));
    return std::get<std::string>(built);
}

const std::vector<Port> stereoIn { { "in", Signal::audio, 2 } };

// A stereo input that is 1 in every sample.
struct Ones
{
    Buffer buffer { 2, block };
    Ones()
    {
        for (int c = 0; c < 2; ++c)
            std::fill_n(buffer.channel(c), block, 1.0f);
    }
    Channels channels() { return { buffer.data(), 2 }; }
};

} // namespace

TEST_CASE("A grid with nothing on it adds its input points into its output", "[grid]")
{
    Buffer a { 2, block }, b { 1, block }, out { 2, block };
    std::fill_n(a.channel(0), block, 0.25f);
    std::fill_n(a.channel(1), block, 0.5f);
    std::fill_n(b.channel(0), block, 0.125f);
    auto grid = build(GridSpec::through(2), { { "a", Signal::audio, 2 }, { "b", Signal::audio, 1 } });
    const Channels points[] = { { a.data(), 2 }, { b.data(), 1 } };
    grid->process(points, { out.data(), 2 }, block);
    CHECK(out.channel(0)[0] == 0.375f); // a mono point goes to both sides
    CHECK(out.channel(1)[0] == 0.625f);
}

TEST_CASE("A grid refuses what cannot be built, and says why", "[grid]")
{
    CHECK(refusal({ { { 1, "fuzz", {} } }, {} }, stereoIn).find("no block \"fuzz\"") != std::string::npos);
    CHECK(refusal({ { { 1, "gain", { { "gain", 99.0 } } } }, {} }, stereoIn).find("from") != std::string::npos);
    CHECK(refusal({ { { 1, "gain", { { "drive", 1.0 } } } }, {} }, stereoIn).find("no setting") != std::string::npos);
    CHECK(refusal({ {}, { { { 0, 3 }, { 0, 0 } } } }, stereoIn).find("no input point") != std::string::npos);
    CHECK(refusal({ { { 1, "lfo", {} } }, { { { 1, 0 }, { 0, 0 } } } }, stereoIn).find("audio to audio") != std::string::npos);

    // Two gains feeding each other.
    const GridSpec ring { { { 1, "gain", {} }, { 2, "gain", {} } }, { { { 1, 0 }, { 2, 0 } }, { { 2, 0 }, { 1, 0 } } } };
    CHECK(refusal(ring, stereoIn).find("come back round") != std::string::npos);
}

TEST_CASE("Blocks chain in order, whatever order they were listed in", "[grid]")
{
    // in -> gain 2 (-6 dB) -> gain 1 (-6 dB) -> out, listed back to front.
    const GridSpec chain { { { 1, "gain", { { "gain", -6.0 } } }, { 2, "gain", { { "gain", -6.0 } } } },
                           { { { 0, 0 }, { 2, 0 } }, { { 2, 0 }, { 1, 0 } }, { { 1, 0 }, { 0, 0 } } } };
    auto grid = build(chain, stereoIn);
    Ones ones;
    Buffer out { 2, block };
    const Channels points[] = { ones.channels() };
    grid->process(points, { out.data(), 2 }, block);
    CHECK(out.channel(0)[0] == Catch::Approx(std::pow(10.0, -12.0 / 20.0)).epsilon(1e-5));
}

TEST_CASE("An LFO on a gain's modulation input moves the level", "[grid]")
{
    const GridSpec tremolo { { { 1, "gain", {} }, { 2, "lfo", { { "rate", 4.0 }, { "depth", 1.0 } } } },
                             { { { 0, 0 }, { 1, 0 } }, { { 2, 0 }, { 1, 1 } }, { { 1, 0 }, { 0, 0 } } } };
    auto grid = build(tremolo, stereoIn);
    Ones ones;
    Buffer out { 2, block };
    const Channels points[] = { ones.channels() };
    float lowest = 2.0f, highest = 0.0f;
    for (int b = 0; b < 30; ++b) // over 0.3 s, more than one cycle at 4 Hz
    {
        grid->process(points, { out.data(), 2 }, block);
        for (int i = 0; i < block; ++i)
        {
            lowest = std::min(lowest, out.channel(0)[i]);
            highest = std::max(highest, out.channel(0)[i]);
        }
    }
    CHECK(lowest < 0.05f);
    CHECK(highest > 1.9f);
}

TEST_CASE("A delay echoes after its time", "[grid]")
{
    const GridSpec echo { { { 1, "delay", { { "time", 5.0 }, { "feedback", 0.0 }, { "mix", 1.0 } } } },
                          { { { 0, 0 }, { 1, 0 } }, { { 1, 0 }, { 0, 0 } } } };
    auto grid = build(echo, stereoIn);
    Buffer in { 2, block }, out { 2, block };
    in.clear(block);
    in.channel(0)[0] = 1.0f;
    const Channels points[] = { { in.data(), 2 } };
    grid->process(points, { out.data(), 2 }, block);
    CHECK(out.channel(0)[0] == 0.0f);
    CHECK(out.channel(0)[240] == 1.0f); // 5 ms at 48 kHz
}

TEST_CASE("A delay keeps no sample that is not a number", "[grid]")
{
    const GridSpec echo { { { 1, "delay", { { "time", 5.0 }, { "feedback", 0.9 }, { "mix", 0.5 } } } },
                          { { { 0, 0 }, { 1, 0 } }, { { 1, 0 }, { 0, 0 } } } };
    auto grid = build(echo, stereoIn);
    Buffer in { 2, block }, out { 2, block };
    in.clear(block);
    in.channel(0)[0] = std::numeric_limits<float>::quiet_NaN();
    const Channels points[] = { { in.data(), 2 } };
    grid->process(points, { out.data(), 2 }, block);
    in.clear(block);
    for (int b = 0; b < 4; ++b)
    {
        grid->process(points, { out.data(), 2 }, block);
        for (int i = 0; i < block; ++i)
            REQUIRE(std::isfinite(out.channel(0)[i]));
    }
}
