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

// A take in the project's pool of audio: a file in the project's audio folder. Regions play stretches of it.
struct Recording
{
    std::uint64_t id = 0;
    std::string name;
    std::string file; // its name in the project's audio folder, without a folder
    int channels = 2;
    double sampleRate = 48000.0;
    std::int64_t frames = 0;

    bool operator==(const Recording&) const = default;
};

// A note in a region, timed from the region's start.
struct NoteEvent
{
    Ticks at = 0;
    Ticks length = 0;
    int number = 60;
    double velocity = 0.8; // above 0, up to 1

    bool operator==(const NoteEvent&) const = default;
};

// A piece of a track's song lane. On an audio track it plays a stretch of a recording; on an instrument track, notes.
struct Region
{
    std::uint64_t id = 0;
    std::string name;
    Ticks start = 0;

    // On an audio track. Frames are counted at the recording's own sample rate.
    std::uint64_t recording = 0;
    std::int64_t offset = 0; // where in the recording it starts
    std::int64_t frames = 0; // how long it is
    double gainDb = 0.0;
    std::int64_t fadeIn = 0, fadeOut = 0;
    bool reversed = false;

    // On an instrument track.
    Ticks length = 0;
    std::vector<NoteEvent> notes; // in the order they start

    bool operator==(const Region&) const = default;
};

// A row of the live view: the clips launched together.
struct Scene
{
    std::uint64_t id = 0;
    std::string name;

    bool operator==(const Scene&) const = default;
};

// A loop or a phrase in a track's slot of the live view, in one scene's row. Its content is a region that starts at 0, held
// to the same rules: notes on an instrument track, looping every `length` ticks; a stretch of a recording on an audio track,
// looping by its length in time. The content's own id is 0: the clip's id names it.
struct Clip
{
    std::uint64_t id = 0;
    std::uint64_t scene = 0;
    Region content;

    bool operator==(const Clip&) const = default;
};

// The unit of everything: an instrument or recordings, its grid, its strip, its regions on the song's lane, and its clips
// in the live view.
struct Track
{
    std::uint64_t id = 0;
    TrackKind kind = TrackKind::instrument;
    std::string name;
    std::string instrument;   // the instrument that plays its notes, such as "test-synth"; empty for none
    std::uint32_t colour = 0; // 0xRRGGBB
    std::uint64_t group = 0;  // the group it is filed in, or 0
    Strip strip;
    std::vector<Region> regions;

    // Recording. An audio track records the interface's inputs from `input` (counted from 0), one or two of them; an
    // instrument track records the notes played to it.
    int input = 0;
    int inputChannels = 2;
    bool armed = false;   // records when recording starts
    bool monitor = false; // an audio track plays its input through its grid while armed

    std::vector<Clip> clips; // at most one in each scene, in the order of their ids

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
    std::vector<Recording> recordings; // the pool of audio
    std::vector<Scene> scenes;         // the live view's rows, in order
    Ticks launchQuantize = 4 * ticksPerQuarter; // a launch waits for the next multiple of this on the time line; 0 for at once
    std::uint64_t nextId = 1;          // only ever grows, so no id is used twice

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

    Recording* recording(std::uint64_t id);
    const Recording* recording(std::uint64_t id) const;

    // A region, the track it is on, and its place there.
    struct RegionPlace
    {
        Track* track = nullptr;
        std::size_t index = 0;
        Region& region() const { return track->regions[index]; }
    };
    std::optional<RegionPlace> region(std::uint64_t id);
    std::optional<RegionPlace> region(std::uint64_t id) const;

    // Where a region ends on the song's time line. An audio region's end in ticks moves with the tempo.
    Ticks endOf(const Track& track, const Region& region) const;

    Scene* scene(std::uint64_t id);
    const Scene* scene(std::uint64_t id) const;

    // A clip, the track it is on, and its place there.
    struct ClipPlace
    {
        Track* track = nullptr;
        std::size_t index = 0;
        Clip& clip() const { return track->clips[index]; }
    };
    std::optional<ClipPlace> clip(std::uint64_t id);
    std::optional<ClipPlace> clip(std::uint64_t id) const;
};

} // namespace cygnus
