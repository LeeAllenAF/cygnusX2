#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cygnus {

// Musical time, in ticks of a quarter note. Positions are kept in ticks, and turned into bars and beats through the meter
// map and into seconds through the tempo map, so a change of meter or tempo moves nothing that was placed.
using Ticks = std::int64_t;
inline constexpr Ticks ticksPerQuarter = 960;

// A list of changes along the time line: sorted, one at a position, and always one at the start (position 0).
template <typename Position, typename Item>
class Changes
{
public:
    struct Change
    {
        Position at {};
        Item value {};
        bool operator==(const Change&) const = default;
    };

    explicit Changes(Item first) : list_ { Change { Position {}, first } } {}

    bool operator==(const Changes&) const = default;

    const std::vector<Change>& list() const { return list_; }

    // What holds at a position: the last change at or before it. Before the start, the first.
    const Item& at(Position position) const
    {
        const auto after = std::upper_bound(list_.begin(), list_.end(), position,
                                            [](Position p, const Change& change) { return p < change.at; });
        return after == list_.begin() ? list_.front().value : std::prev(after)->value;
    }

    // The change exactly at a position, if there is one.
    std::optional<Item> changeAt(Position position) const
    {
        const auto found = find(position);
        return found == list_.end() ? std::nullopt : std::optional { found->value };
    }

    // Puts a change at a position, in place of one already there. Returns the one it replaced.
    std::optional<Item> set(Position position, Item value)
    {
        const auto place = std::lower_bound(list_.begin(), list_.end(), position,
                                            [](const Change& change, Position p) { return change.at < p; });
        if (place != list_.end() && place->at == position)
            return std::exchange(place->value, value);
        list_.insert(place, Change { position, value });
        return std::nullopt;
    }

    // Takes away the change at a position, never the first. Returns it, or nothing if there was none to take.
    std::optional<Item> remove(Position position)
    {
        const auto found = find(position);
        if (found == list_.end() || found == list_.begin())
            return std::nullopt;
        auto value = found->value;
        list_.erase(found);
        return value;
    }

private:
    typename std::vector<Change>::const_iterator find(Position position) const
    {
        return std::find_if(list_.begin(), list_.end(), [&](const Change& change) { return change.at == position; });
    }

    std::vector<Change> list_;
};

// A time signature: so many beats of a unit to the bar. 6/8 is six eighth notes.
struct Meter
{
    int beats = 4; // the upper number
    int unit = 4;  // the lower number: 4 for a quarter note, 8 for an eighth

    bool operator==(const Meter&) const = default;

    bool valid() const { return beats >= 1 && beats <= 64 && (unit == 1 || unit == 2 || unit == 4 || unit == 8 || unit == 16 || unit == 32); }
    Ticks beatLength() const { return ticksPerQuarter * 4 / unit; }
    Ticks barLength() const { return beatLength() * beats; }
};

// A position in bars, beats and ticks, each counted from 0. People see bars and beats counted from 1.
struct BarBeat
{
    std::int64_t bar = 0;
    std::int64_t beat = 0;
    Ticks tick = 0;

    bool operator==(const BarBeat&) const = default;
};

// The meter of each bar. A change of meter starts at the beginning of a bar; positions are bars.
class MeterMap : public Changes<std::int64_t, Meter>
{
public:
    MeterMap() : Changes(Meter {}) {}

    Ticks barStart(std::int64_t bar) const;
    BarBeat position(Ticks ticks) const;
    Ticks ticksAt(BarBeat position) const;
};

// The tempo from each position on, in beats of a quarter note a minute. Changes are steps; ramps come later.
class TempoMap : public Changes<Ticks, double>
{
public:
    static constexpr double slowest = 20.0;
    static constexpr double fastest = 999.0;

    TempoMap() : Changes(120.0) {}

    double secondsAt(Ticks ticks) const;
    Ticks ticksAt(double seconds) const;
};

// A scale, as the half steps above its root that belong to it: a bit for each, the lowest for the root itself.
struct Scale
{
    std::string_view id;   // saved in projects: never change one
    std::string_view name; // shown to people
    std::uint16_t notes;
};

// Every scale a key can have, kept from Junk Synth. New ones go at the end.
const std::array<Scale, 18>& scales();

// The place in scales() of a scale, by its id or its name, whatever the size of the letters.
std::optional<int> scaleCalled(std::string_view idOrName);

// The key a piece is in: a root and a scale. The chromatic scale, the first, means no key.
struct Key
{
    int root = 0;  // 0 for C .. 11 for B
    int scale = 0; // its place in scales()

    bool operator==(const Key&) const = default;

    bool valid() const { return root >= 0 && root <= 11 && scale >= 0 && scale < static_cast<int>(scales().size()); }
    bool has(int note) const; // whether a MIDI note belongs to it
    std::string name() const; // "D Dorian", or "No key"
};

// The key from each position on.
class KeyMap : public Changes<Ticks, Key>
{
public:
    KeyMap() : Changes(Key {}) {}
};

struct TimeMaps
{
    MeterMap meters;
    TempoMap tempos;
    KeyMap keys;

    bool operator==(const TimeMaps&) const = default;
};

} // namespace cygnus
