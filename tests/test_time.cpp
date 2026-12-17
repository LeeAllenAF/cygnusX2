#include "core/Time.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

TEST_CASE("A song starts in 4/4 at 120, in no key", "[time]")
{
    const TimeMaps time;
    CHECK(time.meters.at(0) == Meter { 4, 4 });
    CHECK(time.tempos.at(0) == 120.0);
    CHECK(time.keys.at(0).name() == "No key");
}

TEST_CASE("Bars and beats follow the meter, and come back to the same ticks", "[time]")
{
    MeterMap meters;
    CHECK(meters.barStart(2) == 2 * 3840);
    CHECK(meters.position(2 * 3840 + 3 * 960 + 5) == BarBeat { 2, 3, 5 });

    // 6/8 from bar 4: a bar of six eighth notes.
    meters.set(4, Meter { 6, 8 });
    CHECK(meters.barStart(5) == 4 * 3840 + 2880);
    CHECK(meters.position(meters.barStart(5)) == BarBeat { 5, 0, 0 });
    CHECK(meters.position(meters.barStart(5) + 2 * 480 + 10) == BarBeat { 5, 2, 10 });

    for (Ticks ticks = 0; ticks < 12 * 3840; ticks += 337)
        CHECK(meters.ticksAt(meters.position(ticks)) == ticks);
}

TEST_CASE("Before the start, bars count down from -1", "[time]")
{
    const MeterMap meters;
    CHECK(meters.position(-1) == BarBeat { -1, 3, 959 });
    CHECK(meters.barStart(-2) == -2 * 3840);
}

TEST_CASE("Tempo changes turn ticks into seconds and back", "[time]")
{
    TempoMap tempos;
    CHECK(tempos.secondsAt(960) == Catch::Approx(0.5));
    CHECK(tempos.ticksAt(0.5) == 960);

    tempos.set(3840, 60.0);
    CHECK(tempos.secondsAt(3840) == Catch::Approx(2.0));
    CHECK(tempos.secondsAt(3840 + 960) == Catch::Approx(3.0));
    CHECK(tempos.ticksAt(3.0) == 4800);
    CHECK(tempos.at(4000) == 60.0);
}

TEST_CASE("The first change cannot be taken away, and setting one says what it replaced", "[time]")
{
    TempoMap tempos;
    CHECK_FALSE(tempos.remove(0));
    CHECK(tempos.set(0, 90.0) == 120.0);
    CHECK_FALSE(tempos.set(960, 100.0));
    CHECK(tempos.remove(960) == 100.0);
    CHECK(tempos.list().size() == 1);
}

TEST_CASE("A key knows its notes, and its scale by id or by name", "[time]")
{
    const Key dDorian { 2, *scaleCalled("dorian") };
    CHECK(dDorian.name() == "D Dorian");
    CHECK(dDorian.has(62));      // D
    CHECK(dDorian.has(65));      // F
    CHECK_FALSE(dDorian.has(66)); // F#
    CHECK(scaleCalled("Harmonic minor") == 3);
    CHECK(scaleCalled("harmonic-minor") == 3);
    CHECK_FALSE(scaleCalled("nonsense"));
}
