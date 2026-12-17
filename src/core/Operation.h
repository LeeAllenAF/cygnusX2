#pragma once

#include "core/Project.h"
#include "core/Value.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cygnus {

// The operations: every way a project changes. The window, controllers, agents, undo and the journal all change a project
// through these and nothing else. Their names (operationName) are used by agents and saved in journals: never change one.

struct AddTrack
{
    std::uint64_t id = 0; // 0 for a new one; given when redone or replayed
    TrackKind kind = TrackKind::instrument;
    int index = -1;         // its place in the track list; -1 for the end
    std::string name;       // empty for one chosen from its kind
    std::string instrument; // such as "test-synth"; empty for none
};

struct RemoveTrack
{
    std::uint64_t id = 0;
};

// Puts a removed track back as it was: what undo does to RemoveTrack.
struct RestoreTrack
{
    Track track;
    int index = -1;
};

struct MoveTrack
{
    std::uint64_t id = 0;
    int index = 0;
};

struct AddGroup
{
    std::uint64_t id = 0;
    std::string name;
    std::uint64_t parent = 0;
};

// Takes a group away. What was in it moves to the group it was in.
struct RemoveGroup
{
    std::uint64_t id = 0;
};

struct RestoreGroup
{
    Group group;
    int index = -1;
};

struct AddBus
{
    std::uint64_t id = 0;
    int index = -1;
    std::string name;
};

// Takes a bus away. Strips that output to it output to the master; sends to it go.
struct RemoveBus
{
    std::uint64_t id = 0;
};

struct RestoreBus
{
    Bus bus;
    int index = -1;
};

// Changes one property of one thing, such as a track's name or level. The properties are listed in propertyRules().
struct Set
{
    Ref target;
    std::string property;
    Value value;
};

// Where a track's or a bus's sound goes: the master or a bus. Refused if sound would come back round to it.
struct SetOutput
{
    Ref strip;
    Ref to;
};

// Sends a strip's sound to a bus, or changes a send that is there.
struct SetSend
{
    Ref strip;
    std::uint64_t bus = 0;
    double levelDb = 0.0;
    bool preFader = false;
};

struct RemoveSend
{
    Ref strip;
    std::uint64_t bus = 0;
};

struct SetMeter
{
    std::int64_t bar = 0;
    Meter meter;
};

struct RemoveMeter
{
    std::int64_t bar = 0;
};

struct SetTempo
{
    Ticks at = 0;
    double bpm = 120.0;
};

struct RemoveTempo
{
    Ticks at = 0;
};

struct SetKey
{
    Ticks at = 0;
    Key key;
};

struct RemoveKey
{
    Ticks at = 0;
};

// Puts a recording into the project's pool. Its file is already in the project's audio folder.
struct AddRecording
{
    Recording recording; // id 0 for a new one
};

// Takes a recording out of the pool; refused while a region plays it. The file stays on disk.
struct RemoveRecording
{
    std::uint64_t id = 0;
};

// Puts a region on a track's song lane: a stretch of a recording on an audio track, notes on an instrument track.
struct AddRegion
{
    std::uint64_t track = 0;
    Region region; // id 0 for a new one
    int index = -1;
};

struct RemoveRegion
{
    std::uint64_t id = 0;
};

// Puts a region's whole content in place of what it was: a trim, new notes, an undo. Its id says which.
struct ReplaceRegion
{
    Region region;
};

// Moves a region along the time line, and to another track of the same kind if one is given.
struct MoveRegion
{
    std::uint64_t id = 0;
    Ticks start = 0;
    std::uint64_t track = 0; // 0 for the track it is on
};

// Cuts a region in two at a position inside it. The part after the cut becomes a new region.
struct SplitRegion
{
    std::uint64_t id = 0;
    Ticks at = 0;
    std::uint64_t newId = 0; // 0 for a new one
};

// Puts a block of a kind in the catalog on the grid of a track, a bus or the master, with any settings. Its id is the
// project's; 0 for a new one.
struct AddBlock
{
    Ref owner;
    GridBlock block;
};

// Takes a block off its grid, with every cable that touches it.
struct RemoveBlock
{
    std::uint64_t id = 0;
};

// Joins two ports on a grid. Refused if their signals differ, if they are joined already, or if sound would come back
// round to where it left.
struct Connect
{
    Ref owner;
    GridCable cable;
};

struct Disconnect
{
    Ref owner;
    GridCable cable;
};

// Puts a row in the live view. It also undoes RemoveScene.
struct AddScene
{
    Scene scene; // id 0 for a new one; an empty name for one chosen from its place
    int index = -1;
};

// Takes a row away, with every clip in it; undo brings back the row and the clips.
struct RemoveScene
{
    std::uint64_t id = 0;
};

struct MoveScene
{
    std::uint64_t id = 0;
    int index = 0;
};

// Puts a clip in its scene's slot on a track, in place of what was there: new content, a new clip, an undo. Its id is 0 for
// a new one, or the id of the clip in that slot to change it.
struct PutClip
{
    std::uint64_t track = 0;
    Clip clip;
};

struct RemoveClip
{
    std::uint64_t id = 0;
};

using Operation = std::variant<AddTrack, RemoveTrack, RestoreTrack, MoveTrack, AddGroup, RemoveGroup, RestoreGroup, AddBus,
                               RemoveBus, RestoreBus, Set, SetOutput, SetSend, RemoveSend, SetMeter, RemoveMeter, SetTempo,
                               RemoveTempo, SetKey, RemoveKey, AddRecording, RemoveRecording, AddRegion, RemoveRegion,
                               ReplaceRegion, MoveRegion, SplitRegion, AddBlock, RemoveBlock, Connect, Disconnect,
                               AddScene, RemoveScene, MoveScene, PutClip, RemoveClip>;

// "add-track", "set", "set-meter"...
std::string_view operationName(const Operation& operation);

// Why something was refused: a stable word for programs, and a sentence for people.
struct Error
{
    std::string code; // such as "not-found", "out-of-range", "would-loop"
    std::string message;
};

// What applying an operation did.
struct Applied
{
    Operation done;              // as applied, with a new id or a default filled in: replaying it does the same again
    std::vector<Operation> undo; // the operations that take it back, in the order to apply them
    std::optional<Error> error;  // set when it was refused, and then nothing changed
};

// Applies one operation to a project, or refuses it and changes nothing. Not called apply: an Operation is a
// std::variant, so argument-dependent lookup would also find std::apply.
Applied applyTo(Project& project, const Operation& operation);

// The properties Set can change, for help, checks and agents.
struct PropertyRule
{
    Kind kind;
    std::string_view name;
    std::string_view type; // "text", "number", "flag", "colour", "id"
    std::string_view about;
};
const std::vector<PropertyRule>& propertyRules();

// A property's value now, or nothing if the thing or the property does not exist.
std::optional<Value> property(const Project& project, Ref target, std::string_view name);

} // namespace cygnus
