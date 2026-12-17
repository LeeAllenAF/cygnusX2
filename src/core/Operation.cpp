#include "core/Operation.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>

namespace cygnus {

namespace {

constexpr std::array<std::string_view, 20> operationNames {
    "add-track", "remove-track", "restore-track", "move-track",  "add-group",    "remove-group", "restore-group",
    "add-bus",   "remove-bus",   "restore-bus",   "set",         "set-output",   "set-send",     "remove-send",
    "set-meter", "remove-meter", "set-tempo",     "remove-tempo", "set-key",     "remove-key",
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
    return project.track(id) != nullptr || project.group(id) != nullptr || project.bus(id) != nullptr;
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

    switch (target.kind)
    {
        case Kind::project:
            return name == "name" ? text(project.name) : unknown();
        case Kind::master:
            return name == "level" ? level(project.master.levelDb) : unknown();
        case Kind::track:
        {
            auto& track = *project.track(target.id);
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
                track.instrument = *given;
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

    switch (target.kind)
    {
        case Kind::project:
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
