#include "core/Operation.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <utility>

namespace cygnus {

namespace {

constexpr std::array<std::string_view, 36> operationNames {
    "add-track",     "remove-track",     "restore-track", "move-track",    "add-group",      "remove-group", "restore-group",
    "add-bus",       "remove-bus",       "restore-bus",   "set",           "set-output",     "set-send",     "remove-send",
    "set-meter",     "remove-meter",     "set-tempo",     "remove-tempo",  "set-key",        "remove-key",   "add-recording",
    "remove-recording", "add-region",    "remove-region", "replace-region", "move-region",   "split-region",
    "add-block",     "remove-block",     "connect",       "disconnect",
    "add-scene",     "remove-scene",     "move-scene",    "put-clip",      "remove-clip",
};
static_assert(operationNames.size() == std::variant_size_v<Operation>, "every operation has a name");

// Colours for new tracks, busses and groups, taken in turn by id.
constexpr std::array<std::uint32_t, 8> palette { 0x4FC3F7, 0xF06292, 0xAED581, 0xFFB74D, 0x9575CD, 0x4DB6AC, 0xE57373, 0xFFD54F };

constexpr std::size_t longestName = 200;
constexpr std::int64_t lastBar = 1'000'000;

Error error(std::string code, std::string message)
{
    return { std::move(code), std::move(message) };
}

Applied refused(std::string code, std::string message)
{
    Applied result;
    result.error = error(std::move(code), std::move(message));
    return result;
}

Applied applied(Operation done, std::vector<Operation> undo)
{
    return { std::move(done), std::move(undo), std::nullopt };
}

std::optional<double> asNumber(const Value& value)
{
    if (const auto* number = std::get_if<double>(&value); number != nullptr && std::isfinite(*number))
        return *number;
    if (const auto* whole = std::get_if<std::int64_t>(&value))
        return static_cast<double>(*whole);
    return std::nullopt;
}

std::optional<std::int64_t> asWhole(const Value& value)
{
    if (const auto* whole = std::get_if<std::int64_t>(&value))
        return *whole;
    if (const auto* number = std::get_if<double>(&value);
        number != nullptr && std::isfinite(*number) && *number == std::floor(*number) && std::abs(*number) < 9e15)
        return static_cast<std::int64_t>(*number);
    return std::nullopt;
}

std::optional<Error> checkName(const std::string& name)
{
    if (name.empty())
        return error("bad-value", "A name cannot be empty.");
    if (name.size() > longestName)
        return error("out-of-range", "A name has at most 200 characters.");
    return std::nullopt;
}

// An instrument is named by an id of lower-case letters, digits and dashes. Which ids exist is the engine's to know: an
// unknown one plays nothing, and the engine says so in the log.
std::optional<Error> checkInstrument(const std::string& id)
{
    const auto fits = std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
    if (id.size() > 64 || !fits)
        return error("bad-value", "An instrument is named by up to 64 lower-case letters, digits and dashes, such as \"test-synth\".");
    return std::nullopt;
}

std::optional<Error> checkLevel(double levelDb)
{
    if (levelDb < silentDb || levelDb > loudestDb)
        return error("out-of-range", "A level is from -120 dB, which is silence, to +6 dB.");
    return std::nullopt;
}

bool takenId(const Project& project, std::uint64_t id)
{
    return project.track(id) != nullptr || project.group(id) != nullptr || project.bus(id) != nullptr || project.recording(id) != nullptr
           || project.region(id).has_value() || project.scene(id) != nullptr || project.clip(id).has_value()
           || project.block(id).has_value();
}

std::optional<Error> checkSettings(const ModuleInfo& module, const Settings& settings)
{
    for (const auto& [name, value] : settings)
    {
        const auto* setting = settingOf(module, name);
        if (setting == nullptr)
            return error("unknown-property", std::string { module.name } + " has no setting \"" + name + "\". The catalog lists them.");
        if (auto problem = problemWith(*setting, value); !problem.empty())
            return error("out-of-range", problem);
    }
    return std::nullopt;
}

// Whether sound on a grid goes from one block to another, through its cables.
bool flowsTo(const GridLayout& layout, std::uint64_t from, std::uint64_t to)
{
    std::vector<std::uint64_t> waiting { from }, seen;
    while (!waiting.empty())
    {
        const auto at = waiting.back();
        waiting.pop_back();
        if (at == to)
            return true;
        if (std::find(seen.begin(), seen.end(), at) != seen.end())
            continue;
        seen.push_back(at);
        for (const auto& cable : layout.cables)
            if (cable.from.block == at && cable.to.block != 0)
                waiting.push_back(cable.to.block);
    }
    return false;
}

// Whether a grid's cables take sound from an input point at or past `count`.
bool usesPointsFrom(const GridLayout& layout, std::size_t count)
{
    return std::any_of(layout.cables.begin(), layout.cables.end(),
                       [&](const GridCable& cable) { return cable.from.block == 0 && static_cast<std::size_t>(cable.from.port) >= count; });
}

std::optional<Error> checkCable(const Project& project, Ref owner, const GridLayout& layout, const GridCable& cable)
{
    std::string problem;
    const auto portOf = [&](const GridEnd& end, bool start) -> std::optional<PortInfo> {
        if (end.block == 0)
        {
            if (!start)
            {
                if (end.port != 0)
                    problem = "A grid has one output, port 0.";
                return end.port == 0 ? std::optional { PortInfo { "out", PortSignal::audio, 2 } } : std::nullopt;
            }
            const auto points = project.gridPoints(owner);
            if (end.port < 0 || static_cast<std::size_t>(end.port) >= points.size())
            {
                problem = "The grid has " + std::to_string(points.size()) + " input points, from 0.";
                return std::nullopt;
            }
            return points[static_cast<std::size_t>(end.port)];
        }
        const auto found = std::find_if(layout.blocks.begin(), layout.blocks.end(), [&](const GridBlock& block) { return block.id == end.block; });
        const auto* module = found == layout.blocks.end() ? nullptr : blockCalled(found->kind);
        if (module == nullptr)
        {
            problem = "There is no " + toText(Ref::block(end.block)) + " on this grid.";
            return std::nullopt;
        }
        const auto& ports = start ? module->outputs : module->inputs;
        if (end.port < 0 || static_cast<std::size_t>(end.port) >= ports.size())
        {
            problem = toText(Ref::block(end.block)) + " has " + std::to_string(ports.size()) + (start ? " outputs" : " inputs") + ", from 0.";
            return std::nullopt;
        }
        return ports[static_cast<std::size_t>(end.port)];
    };
    const auto from = portOf(cable.from, true);
    if (!from)
        return error("not-found", problem);
    const auto to = portOf(cable.to, false);
    if (!to)
        return error("not-found", problem);
    if (from->signal != to->signal)
        return error("bad-value", "A cable joins audio to audio, or modulation to modulation.");
    if (std::find(layout.cables.begin(), layout.cables.end(), cable) != layout.cables.end())
        return error("exists", "These two ports are joined already.");
    if (cable.from.block != 0 && cable.to.block != 0 && flowsTo(layout, cable.to.block, cable.from.block))
        return error("would-loop", "Sound on the grid would come back round to where it left.");
    return std::nullopt;
}

// A region fits its track: a stretch inside a recording on an audio track, notes inside it on an instrument track.
std::optional<Error> checkRegion(const Project& project, const Track& track, const Region& region)
{
    if (region.start < 0)
        return error("out-of-range", "A region starts at 0 or later.");
    if (region.name.size() > longestName)
        return error("out-of-range", "A name has at most 200 characters.");
    if (region.gainDb < silentDb || region.gainDb > 24.0)
        return error("out-of-range", "A region's gain is from -120 dB, which is silence, to +24 dB.");
    if (track.kind == TrackKind::audio)
    {
        const auto* source = project.recording(region.recording);
        if (source == nullptr)
            return error("not-found", "A region on an audio track plays a recording, and there is no " + toText(Ref::recording(region.recording)) + ".");
        if (!region.notes.empty() || region.length != 0)
            return error("bad-value", "A region on an audio track plays a recording, not notes.");
        if (region.offset < 0 || region.frames <= 0 || region.offset + region.frames > source->frames)
            return error("out-of-range", "A region plays a stretch inside its recording, which has " + std::to_string(source->frames) + " frames.");
        if (region.fadeIn < 0 || region.fadeOut < 0 || region.fadeIn + region.fadeOut > region.frames)
            return error("out-of-range", "Fades are 0 or longer, and together no longer than the region.");
        return std::nullopt;
    }
    if (region.recording != 0 || region.frames != 0 || region.reversed)
        return error("bad-value", "A region on an instrument track holds notes, not a recording.");
    if (region.length <= 0)
        return error("out-of-range", "A region of notes is at least one tick long.");
    for (const auto& note : region.notes)
        if (note.at < 0 || note.at >= region.length || note.length <= 0 || note.number < 0 || note.number > 127 || !(note.velocity > 0.0)
            || note.velocity > 1.0)
            return error("bad-value", "A note starts inside its region, lasts a tick or more, is 0 to 127, and has a velocity above 0, up to 1.");
    if (!std::is_sorted(region.notes.begin(), region.notes.end(), [](const NoteEvent& a, const NoteEvent& b) { return a.at < b.at; }))
        return error("bad-value", "A region's notes are listed in the order they start.");
    return std::nullopt;
}

// A clip's content is a region that starts at 0, with no id of its own, held to a region's rules.
std::optional<Error> checkClipContent(const Project& project, const Track& track, const Region& content)
{
    if (content.start != 0 || content.id != 0)
        return error("bad-value", "A clip's content starts at 0, and has no id of its own: the clip's id names it.");
    return checkRegion(project, track, content);
}

std::optional<Error> checkFileName(const std::string& file)
{
    if (file.empty() || file.size() > 255 || file == "." || file == ".." || file.find_first_of("/\\:") != std::string::npos)
        return error("bad-value", "A recording's file is a name in the project's audio folder, with no folder of its own.");
    return std::nullopt;
}

// A new id, or the one given if it is free. Ids are shared by every kind, so each names one thing only.
std::optional<std::uint64_t> idFor(const Project& project, std::uint64_t asked)
{
    if (asked == 0)
        return project.nextId;
    if (takenId(project, asked))
        return std::nullopt;
    return asked;
}

int placeFor(int asked, std::size_t size)
{
    return asked < 0 || asked > static_cast<int>(size) ? static_cast<int>(size) : asked;
}

template <typename Thing>
int indexOf(const std::vector<Thing>& things, std::uint64_t id)
{
    const auto found = std::find_if(things.begin(), things.end(), [&](const Thing& thing) { return thing.id == id; });
    return found == things.end() ? -1 : static_cast<int>(found - things.begin());
}

std::string numbered(std::string_view word, std::size_t count)
{
    return std::string { word } + " " + std::to_string(count + 1);
}

// After a restore, references to what has gone since are let go, rather than refusing to bring the thing back.
void letGoOfMissing(const Project& project, Strip& strip)
{
    if (strip.output.kind == Kind::bus && project.bus(strip.output.id) == nullptr)
        strip.output = Ref::master();
    std::erase_if(strip.sends, [&](const Send& send) { return project.bus(send.bus) == nullptr; });
}

std::string notFound(Ref ref)
{
    return "There is no " + toText(ref) + ".";
}

// Whether sending or outputting from a strip to a bus would bring sound back round to the strip.
bool wouldLoop(const Project& project, Ref strip, std::uint64_t bus)
{
    return strip.kind == Kind::bus && (bus == strip.id || project.reaches(bus, strip.id));
}

std::optional<Error> setProperty(Project& project, Ref target, const std::string& name, const Value& value)
{
    const auto where = toText(target) + "." + name;
    const auto unknown = [&] {
        return error("unknown-property", toText(target) + " has no property \"" + name + "\". See the list of properties.");
    };
    const auto wrongType = [&](std::string_view takes) {
        return error("bad-value", where + " takes " + std::string { takes } + ", not " + describe(value) + ".");
    };
    const auto text = [&](std::string& into) -> std::optional<Error> {
        const auto* given = std::get_if<std::string>(&value);
        if (given == nullptr)
            return wrongType("text");
        if (auto problem = checkName(*given))
            return problem;
        into = *given;
        return std::nullopt;
    };
    const auto flag = [&](bool& into) -> std::optional<Error> {
        const auto* given = std::get_if<bool>(&value);
        if (given == nullptr)
            return wrongType("true or false");
        into = *given;
        return std::nullopt;
    };
    const auto colour = [&](std::uint32_t& into) -> std::optional<Error> {
        const auto given = asWhole(value);
        if (!given)
            return wrongType("a colour as a number, 0xRRGGBB");
        if (*given < 0 || *given > 0xFFFFFF)
            return error("out-of-range", where + " is a colour from 0 to 0xFFFFFF.");
        into = static_cast<std::uint32_t>(*given);
        return std::nullopt;
    };
    const auto level = [&](double& into) -> std::optional<Error> {
        const auto given = asNumber(value);
        if (!given)
            return wrongType("a level in dB");
        if (auto problem = checkLevel(*given))
            return problem;
        into = *given;
        return std::nullopt;
    };
    const auto groupId = [&](std::uint64_t& into, std::uint64_t self) -> std::optional<Error> {
        const auto given = asWhole(value);
        if (!given || *given < 0)
            return wrongType("a group's id, or 0 for none");
        const auto id = static_cast<std::uint64_t>(*given);
        if (id != 0 && project.group(id) == nullptr)
            return error("not-found", notFound(Ref::group(id)));
        if (id != 0 && self != 0 && project.within(id, self))
            return error("would-loop", "A group cannot go inside itself, or inside a group within it.");
        into = id;
        return std::nullopt;
    };
    const auto strip = [&](Strip& into) -> std::optional<Error> {
        if (name == "level")
            return level(into.levelDb);
        if (name == "pan")
        {
            const auto given = asNumber(value);
            if (!given)
                return wrongType("a pan from -1, left, to 1, right");
            if (*given < -1.0 || *given > 1.0)
                return error("out-of-range", where + " is from -1, left, to 1, right.");
            into.pan = *given;
            return std::nullopt;
        }
        if (name == "mute")
            return flag(into.mute);
        if (name == "solo")
            return flag(into.solo);
        return unknown();
    };

    const auto whole = [&](int& into, int low, int high) -> std::optional<Error> {
        const auto given = asWhole(value);
        if (!given)
            return wrongType("a whole number");
        if (*given < low || *given > high)
            return error("out-of-range", where + " is from " + std::to_string(low) + " to " + std::to_string(high) + ".");
        into = static_cast<int>(*given);
        return std::nullopt;
    };

    // A region and a clip's content share their properties, and the rules they are checked by.
    const auto regionLike = [&](const Track& track, Region& into, bool clip) -> std::optional<Error> {
        auto changed = into;
        if (name == "name")
        {
            if (auto problem = text(changed.name))
                return problem;
        }
        else if (name == "gain")
        {
            const auto given = asNumber(value);
            if (!given)
                return wrongType("a gain in dB");
            changed.gainDb = *given;
        }
        else if (name == "fade-in" || name == "fade-out")
        {
            const auto given = asWhole(value);
            if (!given)
                return wrongType("a length in frames");
            (name == "fade-in" ? changed.fadeIn : changed.fadeOut) = *given;
        }
        else if (name == "reversed")
        {
            if (auto problem = flag(changed.reversed))
                return problem;
        }
        else
            return unknown();
        if (auto problem = clip ? checkClipContent(project, track, changed) : checkRegion(project, track, changed))
            return problem;
        into = changed;
        return std::nullopt;
    };

    switch (target.kind)
    {
        case Kind::project:
            if (name == "launch-quantize")
            {
                const auto given = asWhole(value);
                if (!given)
                    return wrongType("a length in ticks, 960 a quarter note");
                if (*given < 0)
                    return error("out-of-range", where + " is 0, for at once, or a length in ticks.");
                project.launchQuantize = *given;
                return std::nullopt;
            }
            return name == "name" ? text(project.name) : unknown();
        case Kind::master:
            return name == "level" ? level(project.master.levelDb) : unknown();
        case Kind::recording:
            return name == "name" ? text(project.recording(target.id)->name) : unknown();
        case Kind::block:
        {
            auto& block = project.block(target.id)->block();
            const auto* module = blockCalled(block.kind);
            const auto* info = module == nullptr ? nullptr : settingOf(*module, name);
            if (info == nullptr)
                return unknown();
            const auto given = asNumber(value);
            if (!given)
                return wrongType("a number");
            if (auto problem = problemWith(*info, *given); !problem.empty())
                return error("out-of-range", problem);
            block.settings[name] = *given;
            return std::nullopt;
        }
        case Kind::region:
        {
            const auto place = *project.region(target.id);
            return regionLike(*place.track, place.region(), false);
        }
        case Kind::clip:
        {
            const auto place = *project.clip(target.id);
            return regionLike(*place.track, place.clip().content, true);
        }
        case Kind::scene:
            return name == "name" ? text(project.scene(target.id)->name) : unknown();
        case Kind::track:
        {
            auto& track = *project.track(target.id);
            if (name == "armed")
                return flag(track.armed);
            if (name == "monitor")
                return flag(track.monitor);
            if (name == "input")
                return whole(track.input, 0, 63);
            if (name == "input-channels")
                return whole(track.inputChannels, 1, 2);
            if (name == "name")
                return text(track.name);
            if (name == "colour")
                return colour(track.colour);
            if (name == "group")
                return groupId(track.group, 0);
            if (name == "instrument")
            {
                const auto* given = std::get_if<std::string>(&value);
                if (given == nullptr)
                    return wrongType("an instrument's id, or \"\" for none");
                if (auto problem = checkInstrument(*given))
                    return problem;
                const auto* module = instrumentCalled(*given);
                const auto outputs = module == nullptr ? 0 : instrumentOutputs(*module, track.instrumentSettings).size();
                if (track.kind == TrackKind::instrument && usesPointsFrom(track.grid, outputs))
                    return error("in-use", "A cable on the track's grid takes sound from an output the new instrument does not have.");
                track.instrument = *given;
                return std::nullopt;
            }
            if (name.starts_with("instrument."))
            {
                const auto setting = name.substr(11);
                const auto* module = instrumentCalled(track.instrument);
                if (module == nullptr)
                    return error("not-found", toText(target) + " has no instrument in the catalog, so no setting \"" + setting + "\".");
                const auto* info = settingOf(*module, setting);
                if (info == nullptr)
                    return unknown();
                const auto given = asNumber(value);
                if (!given)
                    return wrongType("a number");
                if (auto problem = problemWith(*info, *given); !problem.empty())
                    return error("out-of-range", problem);
                if (info->shapesOutputs)
                {
                    auto next = track.instrumentSettings;
                    next[setting] = *given;
                    if (usesPointsFrom(track.grid, instrumentOutputs(*module, next).size()))
                        return error("in-use", "A cable on the track's grid takes sound from an output that would go.");
                }
                track.instrumentSettings[setting] = *given;
                return std::nullopt;
            }
            return strip(track.strip);
        }
        case Kind::bus:
        {
            auto& bus = *project.bus(target.id);
            if (name == "name")
                return text(bus.name);
            if (name == "colour")
                return colour(bus.colour);
            return strip(bus.strip);
        }
        case Kind::group:
        {
            auto& group = *project.group(target.id);
            if (name == "name")
                return text(group.name);
            if (name == "colour")
                return colour(group.colour);
            if (name == "folded")
                return flag(group.folded);
            if (name == "parent")
                return groupId(group.parent, group.id);
            return unknown();
        }
    }
    return unknown();
}

struct Applier
{
    Project& project;

    Applied operator()(const AddTrack& op) const
    {
        const auto id = idFor(project, op.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.id) + " is taken.");
        AddTrack done = op;
        done.id = *id;
        done.index = placeFor(op.index, project.tracks.size());
        if (done.name.empty())
        {
            const auto count = std::count_if(project.tracks.begin(), project.tracks.end(), [&](const Track& t) { return t.kind == op.kind; });
            done.name = numbered(op.kind == TrackKind::audio ? "Audio" : "Instrument", static_cast<std::size_t>(count));
        }
        else if (auto problem = checkName(done.name))
            return { {}, {}, problem };
        if (auto problem = checkInstrument(done.instrument))
            return { {}, {}, problem };

        Track track;
        track.id = done.id;
        track.kind = done.kind;
        track.name = done.name;
        track.instrument = done.instrument;
        track.colour = palette[done.id % palette.size()];
        project.tracks.insert(project.tracks.begin() + done.index, std::move(track));
        project.nextId = std::max(project.nextId, done.id + 1);
        return applied(done, { RemoveTrack { done.id } });
    }

    Applied operator()(const RemoveTrack& op) const
    {
        const auto index = indexOf(project.tracks, op.id);
        if (index < 0)
            return refused("not-found", notFound(Ref::track(op.id)));
        auto track = project.tracks[static_cast<std::size_t>(index)];
        project.tracks.erase(project.tracks.begin() + index);
        return applied(op, { RestoreTrack { std::move(track), index } });
    }

    Applied operator()(const RestoreTrack& op) const
    {
        if (op.track.id == 0 || takenId(project, op.track.id))
            return refused("exists", "The id " + std::to_string(op.track.id) + " is taken.");
        RestoreTrack done = op;
        if (done.track.group != 0 && project.group(done.track.group) == nullptr)
            done.track.group = 0;
        letGoOfMissing(project, done.track.strip);
        std::erase_if(done.track.clips, [&](const Clip& clip) { return project.scene(clip.scene) == nullptr; });
        done.index = placeFor(op.index, project.tracks.size());
        project.tracks.insert(project.tracks.begin() + done.index, done.track);
        project.nextId = std::max(project.nextId, done.track.id + 1);
        return applied(done, { RemoveTrack { done.track.id } });
    }

    Applied operator()(const MoveTrack& op) const
    {
        const auto from = indexOf(project.tracks, op.id);
        if (from < 0)
            return refused("not-found", notFound(Ref::track(op.id)));
        MoveTrack done = op;
        done.index = std::clamp(op.index, 0, static_cast<int>(project.tracks.size()) - 1);
        auto track = std::move(project.tracks[static_cast<std::size_t>(from)]);
        project.tracks.erase(project.tracks.begin() + from);
        project.tracks.insert(project.tracks.begin() + done.index, std::move(track));
        return applied(done, { MoveTrack { op.id, from } });
    }

    Applied operator()(const AddGroup& op) const
    {
        const auto id = idFor(project, op.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.id) + " is taken.");
        if (op.parent != 0 && project.group(op.parent) == nullptr)
            return refused("not-found", notFound(Ref::group(op.parent)));
        AddGroup done = op;
        done.id = *id;
        if (done.name.empty())
            done.name = numbered("Group", project.groups.size());
        else if (auto problem = checkName(done.name))
            return { {}, {}, problem };

        Group group;
        group.id = done.id;
        group.name = done.name;
        group.colour = palette[done.id % palette.size()];
        group.parent = done.parent;
        project.groups.push_back(std::move(group));
        project.nextId = std::max(project.nextId, done.id + 1);
        return applied(done, { RemoveGroup { done.id } });
    }

    Applied operator()(const RemoveGroup& op) const
    {
        const auto index = indexOf(project.groups, op.id);
        if (index < 0)
            return refused("not-found", notFound(Ref::group(op.id)));
        const auto group = project.groups[static_cast<std::size_t>(index)];

        // What was in the group moves up to the group it was in; undo files it back.
        std::vector<Operation> undo { RestoreGroup { group, index } };
        for (auto& track : project.tracks)
            if (track.group == group.id)
            {
                undo.push_back(Set { Ref::track(track.id), "group", static_cast<std::int64_t>(group.id) });
                track.group = group.parent;
            }
        for (auto& inner : project.groups)
            if (inner.parent == group.id)
            {
                undo.push_back(Set { Ref::group(inner.id), "parent", static_cast<std::int64_t>(group.id) });
                inner.parent = group.parent;
            }
        project.groups.erase(project.groups.begin() + index);
        return applied(op, std::move(undo));
    }

    Applied operator()(const RestoreGroup& op) const
    {
        if (op.group.id == 0 || takenId(project, op.group.id))
            return refused("exists", "The id " + std::to_string(op.group.id) + " is taken.");
        RestoreGroup done = op;
        if (done.group.parent != 0 && project.group(done.group.parent) == nullptr)
            done.group.parent = 0;
        done.index = placeFor(op.index, project.groups.size());
        project.groups.insert(project.groups.begin() + done.index, done.group);
        project.nextId = std::max(project.nextId, done.group.id + 1);
        return applied(done, { RemoveGroup { done.group.id } });
    }

    Applied operator()(const AddBus& op) const
    {
        const auto id = idFor(project, op.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.id) + " is taken.");
        AddBus done = op;
        done.id = *id;
        done.index = placeFor(op.index, project.busses.size());
        if (done.name.empty())
            done.name = numbered("Bus", project.busses.size());
        else if (auto problem = checkName(done.name))
            return { {}, {}, problem };

        Bus bus;
        bus.id = done.id;
        bus.name = done.name;
        bus.colour = palette[done.id % palette.size()];
        project.busses.insert(project.busses.begin() + done.index, std::move(bus));
        project.nextId = std::max(project.nextId, done.id + 1);
        return applied(done, { RemoveBus { done.id } });
    }

    Applied operator()(const RemoveBus& op) const
    {
        const auto index = indexOf(project.busses, op.id);
        if (index < 0)
            return refused("not-found", notFound(Ref::bus(op.id)));
        const auto bus = project.busses[static_cast<std::size_t>(index)];

        // Strips that output to it go to the master, and sends to it go; undo puts both back.
        std::vector<Operation> undo { RestoreBus { bus, index } };
        const auto letGo = [&](Ref ref, Strip& strip) {
            if (strip.output == Ref::bus(bus.id))
            {
                undo.push_back(SetOutput { ref, strip.output });
                strip.output = Ref::master();
            }
            for (const auto& send : strip.sends)
                if (send.bus == bus.id)
                    undo.push_back(SetSend { ref, send.bus, send.levelDb, send.preFader });
            std::erase_if(strip.sends, [&](const Send& send) { return send.bus == bus.id; });
        };
        for (auto& track : project.tracks)
            letGo(Ref::track(track.id), track.strip);
        for (auto& other : project.busses)
            if (other.id != bus.id)
                letGo(Ref::bus(other.id), other.strip);
        project.busses.erase(project.busses.begin() + index);
        return applied(op, std::move(undo));
    }

    Applied operator()(const RestoreBus& op) const
    {
        if (op.bus.id == 0 || takenId(project, op.bus.id))
            return refused("exists", "The id " + std::to_string(op.bus.id) + " is taken.");
        RestoreBus done = op;
        letGoOfMissing(project, done.bus.strip);
        done.index = placeFor(op.index, project.busses.size());
        project.busses.insert(project.busses.begin() + done.index, done.bus);
        project.nextId = std::max(project.nextId, done.bus.id + 1);
        return applied(done, { RemoveBus { done.bus.id } });
    }

    Applied operator()(const Set& op) const
    {
        if (op.target.kind == Kind::project || op.target.kind == Kind::master ? op.target.id != 0 : !project.exists(op.target))
            return refused("not-found", notFound(op.target));
        const auto before = property(project, op.target, op.property);
        if (auto problem = setProperty(project, op.target, op.property, op.value))
            return { {}, {}, problem };
        // What was set, in the type the property keeps, so comparing it later is exact.
        return applied(Set { op.target, op.property, *property(project, op.target, op.property) },
                       { Set { op.target, op.property, *before } });
    }

    Applied operator()(const SetOutput& op) const
    {
        auto* strip = project.strip(op.strip);
        if (strip == nullptr)
            return refused("not-found", notFound(op.strip));
        if (op.to.kind == Kind::bus)
        {
            if (project.bus(op.to.id) == nullptr)
                return refused("not-found", notFound(op.to));
            if (wouldLoop(project, op.strip, op.to.id))
                return refused("would-loop", "Sound from " + toText(op.to) + " already reaches " + toText(op.strip) + ".");
        }
        else if (op.to != Ref::master())
            return refused("bad-value", "A strip outputs to the master or to a bus.");
        const auto before = strip->output;
        strip->output = op.to;
        return applied(op, { SetOutput { op.strip, before } });
    }

    Applied operator()(const SetSend& op) const
    {
        auto* strip = project.strip(op.strip);
        if (strip == nullptr)
            return refused("not-found", notFound(op.strip));
        if (project.bus(op.bus) == nullptr)
            return refused("not-found", notFound(Ref::bus(op.bus)));
        if (wouldLoop(project, op.strip, op.bus))
            return refused("would-loop", "Sound from " + toText(Ref::bus(op.bus)) + " already reaches " + toText(op.strip) + ".");
        if (auto problem = checkLevel(op.levelDb))
            return { {}, {}, problem };

        const auto existing = std::find_if(strip->sends.begin(), strip->sends.end(), [&](const Send& send) { return send.bus == op.bus; });
        if (existing != strip->sends.end())
        {
            const auto before = *existing;
            *existing = { op.bus, op.levelDb, op.preFader };
            return applied(op, { SetSend { op.strip, before.bus, before.levelDb, before.preFader } });
        }
        strip->sends.push_back({ op.bus, op.levelDb, op.preFader });
        return applied(op, { RemoveSend { op.strip, op.bus } });
    }

    Applied operator()(const RemoveSend& op) const
    {
        auto* strip = project.strip(op.strip);
        if (strip == nullptr)
            return refused("not-found", notFound(op.strip));
        const auto existing = std::find_if(strip->sends.begin(), strip->sends.end(), [&](const Send& send) { return send.bus == op.bus; });
        if (existing == strip->sends.end())
            return refused("not-found", toText(op.strip) + " sends nothing to " + toText(Ref::bus(op.bus)) + ".");
        const auto before = *existing;
        strip->sends.erase(existing);
        return applied(op, { SetSend { op.strip, before.bus, before.levelDb, before.preFader } });
    }

    Applied operator()(const SetMeter& op) const
    {
        if (op.bar < 0 || op.bar > lastBar)
            return refused("out-of-range", "A meter changes at a bar from 0 to 1000000.");
        if (!op.meter.valid())
            return refused("bad-value", "A meter has 1 to 64 beats of a whole, half, quarter, eighth, 16th or 32nd note.");
        const auto before = project.time.meters.set(op.bar, op.meter);
        return applied(op, { before ? Operation { SetMeter { op.bar, *before } } : Operation { RemoveMeter { op.bar } } });
    }

    Applied operator()(const RemoveMeter& op) const
    {
        if (op.bar == 0)
            return refused("not-allowed", "The meter at the start can be changed, not taken away.");
        const auto before = project.time.meters.remove(op.bar);
        if (!before)
            return refused("not-found", "No meter changes at bar " + std::to_string(op.bar) + ".");
        return applied(op, { SetMeter { op.bar, *before } });
    }

    Applied operator()(const SetTempo& op) const
    {
        if (op.at < 0)
            return refused("out-of-range", "A tempo changes at a position of 0 or later.");
        if (!std::isfinite(op.bpm) || op.bpm < TempoMap::slowest || op.bpm > TempoMap::fastest)
            return refused("out-of-range", "A tempo is from 20 to 999 beats a minute.");
        const auto before = project.time.tempos.set(op.at, op.bpm);
        return applied(op, { before ? Operation { SetTempo { op.at, *before } } : Operation { RemoveTempo { op.at } } });
    }

    Applied operator()(const RemoveTempo& op) const
    {
        if (op.at == 0)
            return refused("not-allowed", "The tempo at the start can be changed, not taken away.");
        const auto before = project.time.tempos.remove(op.at);
        if (!before)
            return refused("not-found", "No tempo changes at " + std::to_string(op.at) + ".");
        return applied(op, { SetTempo { op.at, *before } });
    }

    Applied operator()(const SetKey& op) const
    {
        if (op.at < 0)
            return refused("out-of-range", "A key changes at a position of 0 or later.");
        if (!op.key.valid())
            return refused("bad-value", "A key has a root from 0 (C) to 11 (B), and one of the scales.");
        const auto before = project.time.keys.set(op.at, op.key);
        return applied(op, { before ? Operation { SetKey { op.at, *before } } : Operation { RemoveKey { op.at } } });
    }

    Applied operator()(const RemoveKey& op) const
    {
        if (op.at == 0)
            return refused("not-allowed", "The key at the start can be changed, not taken away.");
        const auto before = project.time.keys.remove(op.at);
        if (!before)
            return refused("not-found", "No key changes at " + std::to_string(op.at) + ".");
        return applied(op, { SetKey { op.at, *before } });
    }

    Applied operator()(const AddRecording& op) const
    {
        const auto id = idFor(project, op.recording.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.recording.id) + " is taken.");
        const auto& given = op.recording;
        if (auto problem = checkName(given.name))
            return { {}, {}, problem };
        if (auto problem = checkFileName(given.file))
            return { {}, {}, problem };
        if (given.channels < 1 || given.channels > 8 || given.sampleRate < 8000.0 || given.sampleRate > 384000.0 || given.frames < 0)
            return refused("out-of-range", "A recording has 1 to 8 channels, a sample rate from 8000 to 384000, and 0 frames or more.");
        AddRecording done = op;
        done.recording.id = *id;
        project.recordings.push_back(done.recording);
        project.nextId = std::max(project.nextId, *id + 1);
        return applied(done, { RemoveRecording { *id } });
    }

    Applied operator()(const RemoveRecording& op) const
    {
        const auto index = indexOf(project.recordings, op.id);
        if (index < 0)
            return refused("not-found", notFound(Ref::recording(op.id)));
        for (const auto& track : project.tracks)
            for (const auto& region : track.regions)
                if (region.recording == op.id)
                    return refused("in-use", toText(Ref::region(region.id)) + " plays " + toText(Ref::recording(op.id)) + ".");
        for (const auto& track : project.tracks)
            for (const auto& clip : track.clips)
                if (clip.content.recording == op.id)
                    return refused("in-use", toText(Ref::clip(clip.id)) + " plays " + toText(Ref::recording(op.id)) + ".");
        auto removed = project.recordings[static_cast<std::size_t>(index)];
        project.recordings.erase(project.recordings.begin() + index);
        return applied(op, { AddRecording { std::move(removed) } });
    }

    Applied operator()(const AddRegion& op) const
    {
        auto* track = project.track(op.track);
        if (track == nullptr)
            return refused("not-found", notFound(Ref::track(op.track)));
        const auto id = idFor(project, op.region.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.region.id) + " is taken.");
        AddRegion done = op;
        done.region.id = *id;
        if (done.region.name.empty())
        {
            const auto* source = project.recording(done.region.recording);
            done.region.name = source != nullptr ? source->name : track->name;
        }
        if (auto problem = checkRegion(project, *track, done.region))
            return { {}, {}, problem };
        done.index = placeFor(op.index, track->regions.size());
        track->regions.insert(track->regions.begin() + done.index, done.region);
        project.nextId = std::max(project.nextId, *id + 1);
        return applied(done, { RemoveRegion { *id } });
    }

    Applied operator()(const RemoveRegion& op) const
    {
        const auto place = project.region(op.id);
        if (!place)
            return refused("not-found", notFound(Ref::region(op.id)));
        auto removed = place->region();
        place->track->regions.erase(place->track->regions.begin() + static_cast<std::ptrdiff_t>(place->index));
        return applied(op, { AddRegion { place->track->id, std::move(removed), static_cast<int>(place->index) } });
    }

    Applied operator()(const ReplaceRegion& op) const
    {
        const auto place = project.region(op.region.id);
        if (!place)
            return refused("not-found", notFound(Ref::region(op.region.id)));
        if (auto problem = checkRegion(project, *place->track, op.region))
            return { {}, {}, problem };
        auto before = std::exchange(place->region(), op.region);
        return applied(op, { ReplaceRegion { std::move(before) } });
    }

    Applied operator()(const MoveRegion& op) const
    {
        const auto place = project.region(op.id);
        if (!place)
            return refused("not-found", notFound(Ref::region(op.id)));
        if (op.start < 0)
            return refused("out-of-range", "A region starts at 0 or later.");
        auto* from = place->track;
        auto* to = op.track == 0 ? from : project.track(op.track);
        if (to == nullptr)
            return refused("not-found", notFound(Ref::track(op.track)));
        if (to->kind != from->kind)
            return refused("bad-value", "A region moves only to a track of the same kind.");

        MoveRegion done { op.id, op.start, to->id };
        const MoveRegion undo { op.id, place->region().start, from->id };
        if (to == from)
            place->region().start = op.start;
        else
        {
            auto moved = place->region();
            moved.start = op.start;
            from->regions.erase(from->regions.begin() + static_cast<std::ptrdiff_t>(place->index));
            to->regions.push_back(std::move(moved));
        }
        return applied(done, { undo });
    }

    Applied operator()(const SplitRegion& op) const
    {
        const auto place = project.region(op.id);
        if (!place)
            return refused("not-found", notFound(Ref::region(op.id)));
        const auto& track = *place->track;
        const auto original = place->region();
        if (op.at <= original.start || op.at >= project.endOf(track, original))
            return refused("out-of-range", "A region is cut at a position inside it.");
        const auto newId = idFor(project, op.newId);
        if (!newId)
            return refused("exists", "The id " + std::to_string(op.newId) + " is taken.");

        auto first = original, second = original;
        second.id = *newId;
        second.start = op.at;
        if (track.kind == TrackKind::audio)
        {
            // How far into the region the cut falls, in the recording's frames.
            const auto& tempos = project.time.tempos;
            const auto rate = project.recording(original.recording)->sampleRate;
            const auto cut = std::clamp<std::int64_t>(std::llround((tempos.secondsAt(op.at) - tempos.secondsAt(original.start)) * rate), 1, original.frames - 1);
            first.frames = cut;
            second.frames = original.frames - cut;
            // Played backwards, the first part of the time line holds the last frames of the stretch.
            if (original.reversed)
                first.offset = original.offset + original.frames - cut;
            else
                second.offset = original.offset + cut;
            first.fadeOut = 0;
            first.fadeIn = std::min(first.fadeIn, first.frames);
            second.fadeIn = 0;
            second.fadeOut = std::min(second.fadeOut, second.frames);
        }
        else
        {
            const auto cut = op.at - original.start;
            first.length = cut;
            second.length = original.length - cut;
            first.notes.clear();
            second.notes.clear();
            for (auto note : original.notes)
            {
                if (note.at < cut)
                {
                    note.length = std::min(note.length, cut - note.at);
                    first.notes.push_back(note);
                }
                else
                {
                    note.at -= cut;
                    second.notes.push_back(note);
                }
            }
        }
        place->region() = first;
        place->track->regions.insert(place->track->regions.begin() + static_cast<std::ptrdiff_t>(place->index) + 1, second);
        project.nextId = std::max(project.nextId, *newId + 1);
        return applied(SplitRegion { op.id, op.at, *newId }, { RemoveRegion { *newId }, ReplaceRegion { original } });
    }

    Applied operator()(const AddBlock& op) const
    {
        auto* layout = project.grid(op.owner);
        if (layout == nullptr)
            return refused("not-found", "A block goes on the grid of a track, a bus or the master; there is no " + toText(op.owner) + ".");
        const auto* module = blockCalled(op.block.kind);
        if (module == nullptr)
            return refused("not-found", "There is no block \"" + op.block.kind + "\". The catalog lists them.");
        if (auto problem = checkSettings(*module, op.block.settings))
            return { {}, {}, problem };
        const auto id = idFor(project, op.block.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.block.id) + " is taken.");
        AddBlock done = op;
        done.block.id = *id;
        layout->blocks.push_back(done.block);
        project.nextId = std::max(project.nextId, *id + 1);
        return applied(done, { RemoveBlock { *id } });
    }

    Applied operator()(const RemoveBlock& op) const
    {
        const auto place = project.block(op.id);
        if (!place)
            return refused("not-found", notFound(Ref::block(op.id)));
        auto& layout = *place->grid;
        // Undo puts the block back first, then its cables.
        std::vector<Operation> undo { AddBlock { place->owner, place->block() } };
        const auto touches = [&](const GridCable& cable) { return cable.from.block == op.id || cable.to.block == op.id; };
        for (const auto& cable : layout.cables)
            if (touches(cable))
                undo.push_back(Connect { place->owner, cable });
        std::erase_if(layout.cables, touches);
        layout.blocks.erase(layout.blocks.begin() + static_cast<std::ptrdiff_t>(place->index));
        return applied(op, std::move(undo));
    }

    Applied operator()(const Connect& op) const
    {
        auto* layout = project.grid(op.owner);
        if (layout == nullptr)
            return refused("not-found", notFound(op.owner));
        if (auto problem = checkCable(project, op.owner, *layout, op.cable))
            return { {}, {}, problem };
        layout->cables.push_back(op.cable);
        return applied(op, { Disconnect { op.owner, op.cable } });
    }

    Applied operator()(const Disconnect& op) const
    {
        auto* layout = project.grid(op.owner);
        if (layout == nullptr)
            return refused("not-found", notFound(op.owner));
        const auto found = std::find(layout->cables.begin(), layout->cables.end(), op.cable);
        if (found == layout->cables.end())
            return refused("not-found", "Those two ports are not joined.");
        layout->cables.erase(found);
        return applied(op, { Connect { op.owner, op.cable } });
    }

    Applied operator()(const AddScene& op) const
    {
        const auto id = idFor(project, op.scene.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.scene.id) + " is taken.");
        AddScene done = op;
        done.scene.id = *id;
        done.index = placeFor(op.index, project.scenes.size());
        if (done.scene.name.empty())
            done.scene.name = numbered("Scene", project.scenes.size());
        else if (auto problem = checkName(done.scene.name))
            return { {}, {}, problem };
        project.scenes.insert(project.scenes.begin() + done.index, done.scene);
        project.nextId = std::max(project.nextId, *id + 1);
        return applied(done, { RemoveScene { *id } });
    }

    Applied operator()(const RemoveScene& op) const
    {
        const auto index = indexOf(project.scenes, op.id);
        if (index < 0)
            return refused("not-found", notFound(Ref::scene(op.id)));
        // Its clips go with it. Undo brings the row back first, then each clip.
        std::vector<Operation> undo { AddScene { project.scenes[static_cast<std::size_t>(index)], index } };
        for (auto& track : project.tracks)
        {
            for (const auto& clip : track.clips)
                if (clip.scene == op.id)
                    undo.push_back(PutClip { track.id, clip });
            std::erase_if(track.clips, [&](const Clip& clip) { return clip.scene == op.id; });
        }
        project.scenes.erase(project.scenes.begin() + index);
        return applied(op, std::move(undo));
    }

    Applied operator()(const MoveScene& op) const
    {
        const auto from = indexOf(project.scenes, op.id);
        if (from < 0)
            return refused("not-found", notFound(Ref::scene(op.id)));
        MoveScene done = op;
        done.index = std::clamp(op.index, 0, static_cast<int>(project.scenes.size()) - 1);
        auto scene = std::move(project.scenes[static_cast<std::size_t>(from)]);
        project.scenes.erase(project.scenes.begin() + from);
        project.scenes.insert(project.scenes.begin() + done.index, std::move(scene));
        return applied(done, { MoveScene { op.id, from } });
    }

    Applied operator()(const PutClip& op) const
    {
        auto* track = project.track(op.track);
        if (track == nullptr)
            return refused("not-found", notFound(Ref::track(op.track)));
        if (project.scene(op.clip.scene) == nullptr)
            return refused("not-found", notFound(Ref::scene(op.clip.scene)));
        auto& clips = track->clips;
        const auto there = std::find_if(clips.begin(), clips.end(), [&](const Clip& clip) { return clip.scene == op.clip.scene; });
        // The clip in the slot keeps its id when it is given; any other id must be free.
        const auto same = op.clip.id != 0 && there != clips.end() && there->id == op.clip.id;
        const auto id = same ? std::optional { op.clip.id } : idFor(project, op.clip.id);
        if (!id)
            return refused("exists", "The id " + std::to_string(op.clip.id) + " is taken.");
        PutClip done = op;
        done.clip.id = *id;
        if (done.clip.content.name.empty())
        {
            const auto* source = project.recording(done.clip.content.recording);
            done.clip.content.name = source != nullptr ? source->name : track->name;
        }
        if (auto problem = checkClipContent(project, *track, done.clip.content))
            return { {}, {}, problem };

        std::vector<Operation> undo;
        if (there != clips.end())
        {
            undo.push_back(PutClip { track->id, *there });
            clips.erase(there);
        }
        else
            undo.push_back(RemoveClip { *id });
        // Clips are kept in the order of their ids, so undo puts one back exactly where it was.
        const auto place = std::upper_bound(clips.begin(), clips.end(), *id, [](std::uint64_t value, const Clip& clip) { return value < clip.id; });
        clips.insert(place, done.clip);
        project.nextId = std::max(project.nextId, *id + 1);
        return applied(done, std::move(undo));
    }

    Applied operator()(const RemoveClip& op) const
    {
        const auto place = project.clip(op.id);
        if (!place)
            return refused("not-found", notFound(Ref::clip(op.id)));
        auto removed = place->clip();
        place->track->clips.erase(place->track->clips.begin() + static_cast<std::ptrdiff_t>(place->index));
        return applied(op, { PutClip { place->track->id, std::move(removed) } });
    }
};

} // namespace

std::string describe(const Value& value)
{
    if (const auto* flag = std::get_if<bool>(&value))
        return *flag ? "true" : "false";
    if (const auto* whole = std::get_if<std::int64_t>(&value))
        return std::to_string(*whole);
    if (const auto* number = std::get_if<double>(&value))
    {
        std::array<char, 32> buffer {};
        const auto [end, problem] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), *number);
        return problem == std::errc {} ? std::string { buffer.data(), end } : std::string { "a number" };
    }
    return "\"" + std::get<std::string>(value) + "\"";
}

std::string_view operationName(const Operation& operation)
{
    return operationNames[operation.index()];
}

Applied applyTo(Project& project, const Operation& operation)
{
    return std::visit(Applier { project }, operation);
}

const std::vector<PropertyRule>& propertyRules()
{
    static const std::vector<PropertyRule> rules {
        { Kind::project, "name", "text", "The project's name" },
        { Kind::master, "level", "number", "The master's level in dB: -120, silence, to +6" },
        { Kind::track, "name", "text", "Its name, 1 to 200 characters" },
        { Kind::track, "colour", "colour", "Its colour, 0xRRGGBB" },
        { Kind::track, "group", "id", "The group it is filed in, or 0" },
        { Kind::track, "instrument", "text", "The instrument that plays its notes, such as \"test-synth\"; \"\" for none" },
        { Kind::track, "level", "number", "Its level in dB: -120, silence, to +6" },
        { Kind::track, "pan", "number", "Its pan: -1, left, to 1, right" },
        { Kind::track, "mute", "flag", "Whether it is muted" },
        { Kind::track, "solo", "flag", "Whether it is soloed" },
        { Kind::bus, "name", "text", "Its name" },
        { Kind::bus, "colour", "colour", "Its colour, 0xRRGGBB" },
        { Kind::bus, "level", "number", "Its level in dB: -120, silence, to +6" },
        { Kind::bus, "pan", "number", "Its pan: -1, left, to 1, right" },
        { Kind::bus, "mute", "flag", "Whether it is muted" },
        { Kind::bus, "solo", "flag", "Whether it is soloed" },
        { Kind::group, "name", "text", "Its name" },
        { Kind::group, "colour", "colour", "Its colour, 0xRRGGBB" },
        { Kind::group, "parent", "id", "The group it is in, or 0" },
        { Kind::group, "folded", "flag", "Whether it is folded in the track list" },
        { Kind::track, "armed", "flag", "Whether it records when recording starts" },
        { Kind::track, "monitor", "flag", "Whether an armed audio track plays its input" },
        { Kind::track, "input", "number", "The first input of the interface an audio track records, from 0" },
        { Kind::track, "input-channels", "number", "How many inputs an audio track records: 1 or 2" },
        { Kind::recording, "name", "text", "Its name" },
        { Kind::region, "name", "text", "Its name" },
        { Kind::region, "gain", "number", "Its gain in dB: -120, silence, to +24" },
        { Kind::region, "fade-in", "number", "An audio region's fade in, in frames" },
        { Kind::region, "fade-out", "number", "An audio region's fade out, in frames" },
        { Kind::region, "reversed", "flag", "Whether an audio region plays backwards" },
        { Kind::track, "instrument.<setting>", "number", "A setting of its instrument; the catalog lists them, with their units and ranges" },
        { Kind::block, "<setting>", "number", "A setting of the block; the catalog lists them, with their units and ranges" },
        { Kind::project, "launch-quantize", "number", "Where launches in the live view wait for: a multiple of this many ticks on the time line, 960 a quarter note; 0 for at once" },
        { Kind::scene, "name", "text", "Its name" },
        { Kind::clip, "name", "text", "Its name" },
        { Kind::clip, "gain", "number", "Its gain in dB: -120, silence, to +24" },
        { Kind::clip, "fade-in", "number", "An audio clip's fade in, in frames, each time round" },
        { Kind::clip, "fade-out", "number", "An audio clip's fade out, in frames, each time round" },
        { Kind::clip, "reversed", "flag", "Whether an audio clip plays backwards" },
    };
    return rules;
}

std::optional<Value> property(const Project& project, Ref target, std::string_view name)
{
    const auto strip = [&](const Strip& from) -> std::optional<Value> {
        if (name == "level")
            return Value { from.levelDb };
        if (name == "pan")
            return Value { from.pan };
        if (name == "mute")
            return Value { from.mute };
        if (name == "solo")
            return Value { from.solo };
        return std::nullopt;
    };
    const auto regionLike = [&](const Region& region) -> std::optional<Value> {
        if (name == "name")
            return Value { region.name };
        if (name == "gain")
            return Value { region.gainDb };
        if (name == "fade-in")
            return Value { static_cast<std::int64_t>(region.fadeIn) };
        if (name == "fade-out")
            return Value { static_cast<std::int64_t>(region.fadeOut) };
        if (name == "reversed")
            return Value { region.reversed };
        return std::nullopt;
    };

    switch (target.kind)
    {
        case Kind::project:
            if (name == "launch-quantize")
                return Value { static_cast<std::int64_t>(project.launchQuantize) };
            return name == "name" ? std::optional { Value { project.name } } : std::nullopt;
        case Kind::master:
            return name == "level" ? std::optional { Value { project.master.levelDb } } : std::nullopt;
        case Kind::track:
            if (const auto* track = project.track(target.id))
            {
                if (name == "name")
                    return Value { track->name };
                if (name == "colour")
                    return Value { static_cast<std::int64_t>(track->colour) };
                if (name == "group")
                    return Value { static_cast<std::int64_t>(track->group) };
                if (name == "instrument")
                    return Value { track->instrument };
                if (name == "armed")
                    return Value { track->armed };
                if (name == "monitor")
                    return Value { track->monitor };
                if (name == "input")
                    return Value { static_cast<std::int64_t>(track->input) };
                if (name == "input-channels")
                    return Value { static_cast<std::int64_t>(track->inputChannels) };
                if (name.starts_with("instrument."))
                {
                    const auto* module = instrumentCalled(track->instrument);
                    const auto setting = name.substr(11);
                    if (module == nullptr || settingOf(*module, setting) == nullptr)
                        return std::nullopt;
                    return Value { valueOf(*module, track->instrumentSettings, setting) };
                }
                return strip(track->strip);
            }
            return std::nullopt;
        case Kind::bus:
            if (const auto* bus = project.bus(target.id))
            {
                if (name == "name")
                    return Value { bus->name };
                if (name == "colour")
                    return Value { static_cast<std::int64_t>(bus->colour) };
                return strip(bus->strip);
            }
            return std::nullopt;
        case Kind::recording:
            if (const auto* source = project.recording(target.id); source != nullptr && name == "name")
                return Value { source->name };
            return std::nullopt;
        case Kind::block:
            if (const auto place = project.block(target.id))
                if (const auto* module = blockCalled(place->block().kind); module != nullptr && settingOf(*module, name) != nullptr)
                    return Value { valueOf(*module, place->block().settings, name) };
            return std::nullopt;
        case Kind::region:
            if (const auto place = project.region(target.id))
                return regionLike(place->region());
            return std::nullopt;
        case Kind::clip:
            if (const auto place = project.clip(target.id))
                return regionLike(place->clip().content);
            return std::nullopt;
        case Kind::scene:
            if (const auto* scene = project.scene(target.id); scene != nullptr && name == "name")
                return Value { scene->name };
            return std::nullopt;
        case Kind::group:
            if (const auto* group = project.group(target.id))
            {
                if (name == "name")
                    return Value { group->name };
                if (name == "colour")
                    return Value { static_cast<std::int64_t>(group->colour) };
                if (name == "parent")
                    return Value { static_cast<std::int64_t>(group->parent) };
                if (name == "folded")
                    return Value { group->folded };
            }
            return std::nullopt;
    }
    return std::nullopt;
}

} // namespace cygnus
