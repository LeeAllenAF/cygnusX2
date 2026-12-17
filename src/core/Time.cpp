#include "core/Time.h"

#include <cctype>
#include <cmath>

namespace cygnus {

namespace {

// Division that rounds towards minus infinity, so bars before the start count down from -1.
std::int64_t floorDivide(std::int64_t value, std::int64_t by)
{
    const auto quotient = value / by;
    return (value % by != 0 && (value < 0) != (by < 0)) ? quotient - 1 : quotient;
}

constexpr std::array<Scale, 18> allScales { {
    { "chromatic", "Chromatic", 0b111111111111 },
    { "major", "Major", 0b101010110101 },
    { "minor", "Minor", 0b010110101101 },
    { "harmonic-minor", "Harmonic minor", 0b100110101101 },
    { "melodic-minor", "Melodic minor", 0b101010101101 },
    { "dorian", "Dorian", 0b011010101101 },
    { "phrygian", "Phrygian", 0b010110101011 },
    { "lydian", "Lydian", 0b101011010101 },
    { "mixolydian", "Mixolydian", 0b011010110101 },
    { "locrian", "Locrian", 0b010101101011 },
    { "minor-pentatonic", "Minor pentatonic", 0b010010101001 },
    { "major-pentatonic", "Major pentatonic", 0b001010010101 },
    { "blues", "Blues", 0b010011101001 },
    { "phrygian-dominant", "Phrygian dominant", 0b010110110011 },
    { "hungarian-minor", "Hungarian minor", 0b100111001101 },
    { "double-harmonic", "Double harmonic", 0b100110110011 },
    { "whole-tone", "Whole tone", 0b010101010101 },
    { "diminished", "Diminished", 0b101101101101 },
} };

constexpr std::array<std::string_view, 12> rootNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

bool sameLetters(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
    });
}

} // namespace

Ticks MeterMap::barStart(std::int64_t bar) const
{
    const auto& changes = list();
    if (bar < 0)
        return bar * changes.front().value.barLength();

    Ticks start = 0;
    for (std::size_t i = 0; i < changes.size() && changes[i].at < bar; ++i)
    {
        const auto until = i + 1 < changes.size() ? std::min(bar, changes[i + 1].at) : bar;
        start += (until - changes[i].at) * changes[i].value.barLength();
    }
    return start;
}

BarBeat MeterMap::position(Ticks ticks) const
{
    const auto& changes = list();
    std::size_t segment = 0;
    Ticks segmentStart = 0;

    if (ticks >= 0)
    {
        // Walk to the stretch of one meter that holds the position.
        while (segment + 1 < changes.size())
        {
            const auto length = (changes[segment + 1].at - changes[segment].at) * changes[segment].value.barLength();
            if (ticks < segmentStart + length)
                break;
            segmentStart += length;
            ++segment;
        }
    }

    const auto& meter = changes[segment].value;
    const auto offset = ticks - segmentStart;
    const auto bars = floorDivide(offset, meter.barLength());
    const auto inBar = offset - bars * meter.barLength();
    return { changes[segment].at + bars, inBar / meter.beatLength(), inBar % meter.beatLength() };
}

Ticks MeterMap::ticksAt(BarBeat position) const
{
    return barStart(position.bar) + position.beat * at(position.bar).beatLength() + position.tick;
}

double TempoMap::secondsAt(Ticks ticks) const
{
    const auto& changes = list();
    const auto secondsFor = [](Ticks length, double bpm) { return static_cast<double>(length) / ticksPerQuarter * 60.0 / bpm; };
    if (ticks < 0)
        return secondsFor(ticks, changes.front().value);

    double seconds = 0.0;
    for (std::size_t i = 0; i < changes.size() && changes[i].at < ticks; ++i)
    {
        const auto until = i + 1 < changes.size() ? std::min(ticks, changes[i + 1].at) : ticks;
        seconds += secondsFor(until - changes[i].at, changes[i].value);
    }
    return seconds;
}

Ticks TempoMap::ticksAt(double seconds) const
{
    const auto& changes = list();
    const auto ticksFor = [](double length, double bpm) { return length * bpm / 60.0 * ticksPerQuarter; };
    if (seconds < 0.0)
        return std::llround(ticksFor(seconds, changes.front().value));

    double elapsed = 0.0;
    for (std::size_t i = 0; i + 1 < changes.size(); ++i)
    {
        const auto length = static_cast<double>(changes[i + 1].at - changes[i].at) / ticksPerQuarter * 60.0 / changes[i].value;
        if (seconds < elapsed + length)
            return changes[i].at + std::llround(ticksFor(seconds - elapsed, changes[i].value));
        elapsed += length;
    }
    return changes.back().at + std::llround(ticksFor(seconds - elapsed, changes.back().value));
}

const std::array<Scale, 18>& scales()
{
    return allScales;
}

std::optional<int> scaleCalled(std::string_view idOrName)
{
    for (std::size_t i = 0; i < allScales.size(); ++i)
        if (sameLetters(allScales[i].id, idOrName) || sameLetters(allScales[i].name, idOrName))
            return static_cast<int>(i);
    return std::nullopt;
}

bool Key::has(int note) const
{
    const auto above = ((note - root) % 12 + 12) % 12;
    return (allScales[static_cast<std::size_t>(scale)].notes >> above & 1) != 0;
}

std::string Key::name() const
{
    if (scale == 0)
        return "No key";
    return std::string { rootNames[static_cast<std::size_t>(root)] } + " " + std::string { allScales[static_cast<std::size_t>(scale)].name };
}

} // namespace cygnus
