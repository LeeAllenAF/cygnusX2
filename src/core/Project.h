#pragma once

#include "core/Id.h"
#include "core/Time.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace cygnus {

inline constexpr double silentDb = -120.0; // a level this low is silence
inline constexpr double loudestDb = 6.0;

// What a track turns into sound. The words are saved: never change one, only add.
enum class TrackKind : std::uint8_t
{
    instrument, // notes, played on its instrument
    audio,      // recordings
};

std::string_view nameOf(TrackKind kind);
std::optional<TrackKind> trackKindCalled(std::string_view name);

// Sound a strip sends to a bus besides its output.
struct Send
{
    std::uint64_t bus = 0;
    double levelDb = 0.0;
    bool preFader = false;

    bool operator==(const Send&) const = default;
};

// What a track and a bus share in the mixer.
struct Strip
{
    double levelDb = 0.0;
    double pan = 0.0; // -1 left .. 1 right
    bool mute = false;
    bool solo = false;
    Ref output = Ref::master(); // the master, or a bus
    std::vector<Send> sends;

    bool operator==(const Strip&) const = default;
};

// The unit of everything: an instrument or recordings, its grid, its strip. Its grid and its clips come later.
struct Track
{
    std::uint64_t id = 0;
    TrackKind kind = TrackKind::instrument;
    std::string name;
    std::string instrument;   // the instrument that plays its notes, such as "test-synth"; empty for none
    std::uint32_t colour = 0; // 0xRRGGBB
    std::uint64_t group = 0;  // the group it is filed in, or 0
    Strip strip;

    bool operator==(const Track&) const = default;
};

// A folder of tracks and other groups, for keeping order only. It carries no sound: routing is what busses are for.
struct Group
{
    std::uint64_t id = 0;
    std::string name;
    std::uint32_t colour = 0;
    std::uint64_t parent = 0; // the group it is in, or 0
    bool folded = false;

    bool operator==(const Group&) const = default;
};

// A path for sound, which tracks and other busses send or output to. Its grid comes later.
struct Bus
{
    std::uint64_t id = 0;
    std::string name;
    std::uint32_t colour = 0;
    Strip strip;

    bool operator==(const Bus&) const = default;
};

struct Master
{
    double levelDb = 0.0;

    bool operator==(const Master&) const = default;
};

// One piece of music. Change it only through operations (core/Operation.h), so every change can be undone, logged and
// told to whoever listens.
struct Project
{
    std::string name = "Untitled";
    TimeMaps time;
    std::vector<Track> tracks; // in the order of the track list
    std::vector<Group> groups;
    std::vector<Bus> busses; // in the order of the mixer
    Master master;
    std::uint64_t nextId = 1; // only ever grows, so no id is used twice

    bool operator==(const Project&) const = default;

    Track* track(std::uint64_t id);
    const Track* track(std::uint64_t id) const;
    Group* group(std::uint64_t id);
    const Group* group(std::uint64_t id) const;
    Bus* bus(std::uint64_t id);
    const Bus* bus(std::uint64_t id) const;

    // A track's or a bus's strip, or nothing.
    Strip* strip(Ref ref);
    const Strip* strip(Ref ref) const;

    bool exists(Ref ref) const;

    // Whether sound from one bus reaches another, through outputs and sends. A bus reaches itself.
    bool reaches(std::uint64_t fromBus, std::uint64_t toBus) const;

    // Whether a group is inside another, at any depth. A group is inside itself.
    bool within(std::uint64_t group, std::uint64_t outer) const;
};

} // namespace cygnus
