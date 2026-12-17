#include "files/ProjectFiles.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace cygnus::files {

namespace {

constexpr const char* formatName = "cygnusx2-project";

// Reading stops at the first thing wrong. Inside this file that is an exception; at its edge it becomes an Error.
struct Bad
{
    Error error;
};

[[noreturn]] void bad(std::string message)
{
    throw Bad { { "bad-file", std::move(message) } };
}

juce::String text(std::string_view from)
{
    return juce::String::fromUTF8(from.data(), static_cast<int>(from.size()));
}

class Object
{
public:
    Object& set(const char* key, const juce::var& value)
    {
        object_->setProperty(key, value);
        return *this;
    }

    operator juce::var() const { return juce::var(object_.get()); }

private:
    juce::DynamicObject::Ptr object_ { new juce::DynamicObject() };
};

juce::var whole(std::int64_t value)
{
    return juce::var(static_cast<juce::int64>(value));
}

juce::var refText(Ref ref)
{
    return text(toText(ref));
}

juce::var idOrNull(Kind kind, std::uint64_t id)
{
    return id == 0 ? juce::var() : refText({ kind, id });
}

juce::var valueJson(const Value& value)
{
    if (const auto* flag = std::get_if<bool>(&value))
        return *flag;
    if (const auto* count = std::get_if<std::int64_t>(&value))
        return whole(*count);
    if (const auto* number = std::get_if<double>(&value))
        return *number;
    return text(std::get<std::string>(value));
}

// Reading fields.

const juce::var& need(const juce::var& object, const char* key)
{
    const auto& found = object[key];
    if (found.isVoid())
        bad(std::string { "\"" } + key + "\" is missing.");
    return found;
}

std::string readText(const juce::var& object, const char* key)
{
    const auto& found = need(object, key);
    if (!found.isString())
        bad(std::string { "\"" } + key + "\" should be text.");
    return found.toString().toStdString();
}

std::string readTextOr(const juce::var& object, const char* key, std::string fallback)
{
    return object[key].isVoid() ? fallback : readText(object, key);
}

std::int64_t readWhole(const juce::var& object, const char* key)
{
    const auto& found = need(object, key);
    if (found.isInt() || found.isInt64())
        return static_cast<juce::int64>(found);
    if (found.isDouble() && static_cast<double>(found) == std::floor(static_cast<double>(found)))
        return static_cast<juce::int64>(static_cast<double>(found));
    bad(std::string { "\"" } + key + "\" should be a whole number.");
}

std::int64_t readWholeOr(const juce::var& object, const char* key, std::int64_t fallback)
{
    return object[key].isVoid() ? fallback : readWhole(object, key);
}

int readIndexOr(const juce::var& object, const char* key, int fallback)
{
    return static_cast<int>(std::clamp<std::int64_t>(readWholeOr(object, key, fallback), -1, std::numeric_limits<int>::max()));
}

double readNumber(const juce::var& object, const char* key)
{
    const auto& found = need(object, key);
    if (!(found.isInt() || found.isInt64() || found.isDouble()))
        bad(std::string { "\"" } + key + "\" should be a number.");
    return static_cast<double>(found);
}

bool readFlag(const juce::var& object, const char* key)
{
    const auto& found = need(object, key);
    if (!found.isBool())
        bad(std::string { "\"" } + key + "\" should be true or false.");
    return static_cast<bool>(found);
}

Ref readRef(const juce::var& object, const char* key)
{
    const auto written = readText(object, key);
    const auto ref = refFromText(written);
    if (!ref)
        bad(std::string { "\"" } + key + "\" should name something, such as \"track:3\", not \"" + written + "\".");
    return *ref;
}

std::uint64_t readId(const juce::var& object, const char* key, Kind kind)
{
    const auto ref = readRef(object, key);
    if (ref.kind != kind)
        bad(std::string { "\"" } + key + "\" should name a " + std::string { nameOf(kind) } + ".");
    return ref.id;
}

std::uint64_t readIdOrNone(const juce::var& object, const char* key, Kind kind)
{
    return object[key].isVoid() ? 0 : readId(object, key, kind);
}

const juce::Array<juce::var>& readList(const juce::var& object, const char* key)
{
    const auto* list = need(object, key).getArray();
    if (list == nullptr)
        bad(std::string { "\"" } + key + "\" should be a list.");
    return *list;
}

Value readValue(const juce::var& object, const char* key)
{
    const auto& found = need(object, key);
    if (found.isBool())
        return static_cast<bool>(found);
    if (found.isInt() || found.isInt64())
        return static_cast<std::int64_t>(static_cast<juce::int64>(found));
    if (found.isDouble())
        return static_cast<double>(found);
    if (found.isString())
        return found.toString().toStdString();
    bad(std::string { "\"" } + key + "\" should be text, a number, or true or false.");
}

TrackKind readTrackKind(const juce::var& object)
{
    const auto written = readText(object, "kind");
    const auto kind = trackKindCalled(written);
    if (!kind)
        bad("\"" + written + "\" is not a kind of track.");
    return *kind;
}

Key readKey(const juce::var& object)
{
    Key key;
    key.root = static_cast<int>(readWhole(object, "root"));
    const auto scale = scaleCalled(readText(object, "scale"));
    if (!scale)
        bad("\"" + readText(object, "scale") + "\" is not a scale.");
    key.scale = *scale;
    return key;
}

// The things of a project.

juce::var stripJson(const Strip& strip)
{
    juce::Array<juce::var> sends;
    for (const auto& send : strip.sends)
        sends.add(Object().set("bus", refText(Ref::bus(send.bus))).set("level", send.levelDb).set("preFader", send.preFader));
    return Object()
        .set("level", strip.levelDb)
        .set("pan", strip.pan)
        .set("mute", strip.mute)
        .set("solo", strip.solo)
        .set("output", refText(strip.output))
        .set("sends", sends);
}

Strip readStrip(const juce::var& object)
{
    Strip strip;
    strip.levelDb = readNumber(object, "level");
    strip.pan = readNumber(object, "pan");
    strip.mute = readFlag(object, "mute");
    strip.solo = readFlag(object, "solo");
    strip.output = readRef(object, "output");
    for (const auto& send : readList(object, "sends"))
        strip.sends.push_back({ readId(send, "bus", Kind::bus), readNumber(send, "level"), readFlag(send, "preFader") });
    return strip;
}

juce::var settingsJson(const Settings& settings)
{
    Object object;
    for (const auto& [name, value] : settings)
        object.set(name.c_str(), value);
    return object;
}

Settings readSettings(const juce::var& object, const char* key)
{
    Settings settings;
    const auto& found = object[key];
    if (found.isVoid())
        return settings;
    const auto* properties = found.getDynamicObject();
    if (properties == nullptr)
        bad(std::string { "\"" } + key + "\" should be an object of settings.");
    for (const auto& property : properties->getProperties())
    {
        if (!(property.value.isInt() || property.value.isInt64() || property.value.isDouble()))
            bad("A setting's value should be a number.");
        settings[property.name.toString().toStdString()] = static_cast<double>(property.value);
    }
    return settings;
}

juce::var endJson(const GridEnd& end)
{
    return Object().set("block", idOrNull(Kind::block, end.block)).set("port", end.port);
}

GridEnd readEnd(const juce::var& object)
{
    return { readIdOrNone(object, "block", Kind::block), static_cast<int>(readWhole(object, "port")) };
}

juce::var cableJson(const GridCable& cable)
{
    return Object().set("from", endJson(cable.from)).set("to", endJson(cable.to));
}

GridCable readCable(const juce::var& object)
{
    return { readEnd(need(object, "from")), readEnd(need(object, "to")) };
}

juce::var blockJson(const GridBlock& block)
{
    return Object().set("id", idOrNull(Kind::block, block.id)).set("kind", text(block.kind)).set("settings", settingsJson(block.settings));
}

GridBlock readBlock(const juce::var& object)
{
    return { readId(object, "id", Kind::block), readText(object, "kind"), readSettings(object, "settings") };
}

juce::var gridJson(const GridLayout& layout)
{
    juce::Array<juce::var> blocks, cables;
    for (const auto& block : layout.blocks)
        blocks.add(blockJson(block));
    for (const auto& cable : layout.cables)
        cables.add(cableJson(cable));
    return Object().set("blocks", blocks).set("cables", cables);
}

// Added after version 1 was first written: a grid that is missing is an empty one, which plays straight through.
GridLayout readGrid(const juce::var& object)
{
    GridLayout layout;
    const auto& found = object["grid"];
    if (found.isVoid())
        return layout;
    for (const auto& block : readList(found, "blocks"))
        layout.blocks.push_back(readBlock(block));
    for (const auto& cable : readList(found, "cables"))
        layout.cables.push_back(readCable(cable));
    return layout;
}

juce::var recordingJson(const Recording& recording)
{
    return Object()
        .set("id", refText(Ref::recording(recording.id)))
        .set("name", text(recording.name))
        .set("file", text(recording.file))
        .set("channels", recording.channels)
        .set("sampleRate", recording.sampleRate)
        .set("frames", whole(recording.frames));
}

Recording readRecording(const juce::var& object)
{
    Recording recording;
    recording.id = readId(object, "id", Kind::recording);
    recording.name = readText(object, "name");
    recording.file = readText(object, "file");
    recording.channels = static_cast<int>(readWhole(object, "channels"));
    recording.sampleRate = readNumber(object, "sampleRate");
    recording.frames = readWhole(object, "frames");
    return recording;
}

// A region, or a clip's content, writes only what its kind uses: a stretch of a recording, or notes.
void writeRegionBody(Object& object, const Region& region)
{
    object.set("name", text(region.name)).set("gain", region.gainDb);
    if (region.recording != 0)
        object.set("recording", refText(Ref::recording(region.recording)))
            .set("offset", whole(region.offset))
            .set("frames", whole(region.frames))
            .set("fadeIn", whole(region.fadeIn))
            .set("fadeOut", whole(region.fadeOut))
            .set("reversed", region.reversed);
    else
    {
        juce::Array<juce::var> notes;
        for (const auto& note : region.notes)
            notes.add(Object().set("at", whole(note.at)).set("length", whole(note.length)).set("number", note.number).set("velocity", note.velocity));
        object.set("length", whole(region.length)).set("notes", notes);
    }
}

juce::var regionJson(const Region& region)
{
    Object object;
    object.set("id", refText(Ref::region(region.id))).set("start", whole(region.start));
    writeRegionBody(object, region);
    return object;
}

void readRegionBody(const juce::var& object, Region& region)
{
    region.name = readTextOr(object, "name", {});
    region.gainDb = object["gain"].isVoid() ? 0.0 : readNumber(object, "gain");
    if (!object["recording"].isVoid())
    {
        region.recording = readId(object, "recording", Kind::recording);
        region.offset = readWhole(object, "offset");
        region.frames = readWhole(object, "frames");
        region.fadeIn = readWholeOr(object, "fadeIn", 0);
        region.fadeOut = readWholeOr(object, "fadeOut", 0);
        region.reversed = !object["reversed"].isVoid() && readFlag(object, "reversed");
    }
    else
    {
        region.length = readWhole(object, "length");
        for (const auto& note : readList(object, "notes"))
            region.notes.push_back({ readWhole(note, "at"), readWhole(note, "length"), static_cast<int>(readWhole(note, "number")), readNumber(note, "velocity") });
    }
}

Region readRegion(const juce::var& object)
{
    Region region;
    region.id = readId(object, "id", Kind::region);
    region.start = readWhole(object, "start");
    readRegionBody(object, region);
    return region;
}

// A clip is its id, its scene, and its content's fields; the content starts at 0 and has no id of its own.
juce::var clipJson(const Clip& clip)
{
    Object object;
    object.set("id", refText(Ref::clip(clip.id))).set("scene", refText(Ref::scene(clip.scene)));
    writeRegionBody(object, clip.content);
    return object;
}

Clip readClip(const juce::var& object)
{
    Clip clip;
    clip.id = readId(object, "id", Kind::clip);
    clip.scene = readId(object, "scene", Kind::scene);
    readRegionBody(object, clip.content);
    return clip;
}

juce::var sceneJson(const Scene& scene)
{
    return Object().set("id", refText(Ref::scene(scene.id))).set("name", text(scene.name));
}

Scene readScene(const juce::var& object)
{
    return { readId(object, "id", Kind::scene), readText(object, "name") };
}

juce::var trackJson(const Track& track)
{
    return Object()
        .set("id", refText(Ref::track(track.id)))
        .set("kind", text(nameOf(track.kind)))
        .set("name", text(track.name))
        .set("instrument", text(track.instrument))
        .set("instrumentSettings", settingsJson(track.instrumentSettings))
        .set("grid", gridJson(track.grid))
        .set("colour", whole(track.colour))
        .set("group", idOrNull(Kind::group, track.group))
        .set("strip", stripJson(track.strip))
        .set("regions", [&] {
            juce::Array<juce::var> regions;
            for (const auto& region : track.regions)
                regions.add(regionJson(region));
            return regions;
        }())
        .set("input", track.input)
        .set("inputChannels", track.inputChannels)
        .set("armed", track.armed)
        .set("monitor", track.monitor)
        .set("clips", [&] {
            juce::Array<juce::var> clips;
            for (const auto& clip : track.clips)
                clips.add(clipJson(clip));
            return clips;
        }());
}

Track readTrack(const juce::var& object)
{
    Track track;
    track.id = readId(object, "id", Kind::track);
    track.kind = readTrackKind(object);
    track.name = readText(object, "name");
    track.instrument = readTextOr(object, "instrument", {}); // added after version 1 was first written: missing means none
    track.instrumentSettings = readSettings(object, "instrumentSettings");
    track.grid = readGrid(object);
    track.colour = static_cast<std::uint32_t>(readWhole(object, "colour") & 0xFFFFFF);
    track.group = readIdOrNone(object, "group", Kind::group);
    track.strip = readStrip(need(object, "strip"));
    // Added after version 1 was first written, each with a default that means "as before".
    if (!object["regions"].isVoid())
        for (const auto& region : readList(object, "regions"))
            track.regions.push_back(readRegion(region));
    track.input = static_cast<int>(readWholeOr(object, "input", 0));
    track.inputChannels = static_cast<int>(readWholeOr(object, "inputChannels", 2));
    track.armed = !object["armed"].isVoid() && readFlag(object, "armed");
    track.monitor = !object["monitor"].isVoid() && readFlag(object, "monitor");
    if (!object["clips"].isVoid())
        for (const auto& clip : readList(object, "clips"))
            track.clips.push_back(readClip(clip));
    return track;
}

juce::var groupJson(const Group& group)
{
    return Object()
        .set("id", refText(Ref::group(group.id)))
        .set("name", text(group.name))
        .set("colour", whole(group.colour))
        .set("parent", idOrNull(Kind::group, group.parent))
        .set("folded", group.folded);
}

Group readGroup(const juce::var& object)
{
    Group group;
    group.id = readId(object, "id", Kind::group);
    group.name = readText(object, "name");
    group.colour = static_cast<std::uint32_t>(readWhole(object, "colour") & 0xFFFFFF);
    group.parent = readIdOrNone(object, "parent", Kind::group);
    group.folded = readFlag(object, "folded");
    return group;
}

juce::var busJson(const Bus& bus)
{
    return Object()
        .set("id", refText(Ref::bus(bus.id)))
        .set("name", text(bus.name))
        .set("colour", whole(bus.colour))
        .set("strip", stripJson(bus.strip))
        .set("grid", gridJson(bus.grid));
}

Bus readBus(const juce::var& object)
{
    Bus bus;
    bus.id = readId(object, "id", Kind::bus);
    bus.name = readText(object, "name");
    bus.colour = static_cast<std::uint32_t>(readWhole(object, "colour") & 0xFFFFFF);
    bus.strip = readStrip(need(object, "strip"));
    bus.grid = readGrid(object);
    return bus;
}

// A file written by hand, or by a version with a fault, may not hold together. What can be mended is mended; what cannot
// is refused rather than played.
void checkProject(Project& project)
{
    std::vector<std::uint64_t> ids;
    const auto blocksOf = [&](const GridLayout& layout) {
        for (const auto& block : layout.blocks)
            ids.push_back(block.id);
    };
    for (const auto& track : project.tracks)
    {
        ids.push_back(track.id);
        for (const auto& region : track.regions)
            ids.push_back(region.id);
        blocksOf(track.grid);
        for (const auto& clip : track.clips)
            ids.push_back(clip.id);
    }
    for (const auto& bus : project.busses)
        blocksOf(bus.grid);
    blocksOf(project.master.grid);
    for (const auto& scene : project.scenes)
        ids.push_back(scene.id);
    for (const auto& recording : project.recordings)
        ids.push_back(recording.id);
    for (const auto& group : project.groups)
        ids.push_back(group.id);
    for (const auto& bus : project.busses)
        ids.push_back(bus.id);
    std::sort(ids.begin(), ids.end());
    if (std::adjacent_find(ids.begin(), ids.end()) != ids.end())
        bad("Two things share an id.");
    if (!ids.empty())
        project.nextId = std::max(project.nextId, ids.back() + 1);

    const auto mend = [&](Strip& strip) {
        if (strip.output.kind != Kind::master && (strip.output.kind != Kind::bus || project.bus(strip.output.id) == nullptr))
            strip.output = Ref::master();
        std::erase_if(strip.sends, [&](const Send& send) { return project.bus(send.bus) == nullptr; });
    };
    for (auto& track : project.tracks)
    {
        if (track.group != 0 && project.group(track.group) == nullptr)
            track.group = 0;
        mend(track.strip);
        // A region whose recording is missing from the pool cannot play: it goes, rather than the project failing to open.
        std::erase_if(track.regions, [&](const Region& region) { return track.kind == TrackKind::audio && project.recording(region.recording) == nullptr; });
        // So does a clip in a scene that is not there, or playing a recording that is not.
        std::erase_if(track.clips, [&](const Clip& clip) {
            return project.scene(clip.scene) == nullptr || (track.kind == TrackKind::audio && project.recording(clip.content.recording) == nullptr);
        });
        std::sort(track.clips.begin(), track.clips.end(), [](const Clip& a, const Clip& b) { return a.id < b.id; });
        for (std::size_t i = 0; i < track.clips.size(); ++i)
            for (std::size_t j = i + 1; j < track.clips.size(); ++j)
                if (track.clips[i].scene == track.clips[j].scene)
                    bad(toText(Ref::track(track.id)) + " has two clips in " + toText(Ref::scene(track.clips[i].scene)) + ".");
    }
    for (auto& bus : project.busses)
    {
        mend(bus.strip);
        const auto loops = (bus.strip.output.kind == Kind::bus && project.reaches(bus.strip.output.id, bus.id))
                           || std::any_of(bus.strip.sends.begin(), bus.strip.sends.end(), [&](const Send& send) { return project.reaches(send.bus, bus.id); });
        if (loops)
            bad("Sound from " + toText(Ref::bus(bus.id)) + " comes back round to it.");
    }
    for (auto& group : project.groups)
    {
        if (group.parent != 0 && project.group(group.parent) == nullptr)
            group.parent = 0;
        if (group.parent != 0 && project.within(group.parent, group.id))
            bad(toText(Ref::group(group.id)) + " is inside itself.");
    }
}

Project readProject(const juce::var& json)
{
    if (!json.isObject() || json["format"].toString() != formatName)
        bad("This is not a CygnusX2 project.");
    const auto version = readWhole(json, "version");
    if (version > formatVersion)
        throw Bad { { "newer", "This project was saved by a newer CygnusX2. Update CygnusX2 to open it." } };
    if (version < 1)
        bad("The project's version is not one there has been.");

    Project project;
    project.name = readText(json, "name");
    project.nextId = static_cast<std::uint64_t>(std::max<std::int64_t>(readWhole(json, "nextId"), 1));

    const auto& time = need(json, "time");
    for (const auto& change : readList(time, "meters"))
    {
        const Meter meter { static_cast<int>(readWhole(change, "beats")), static_cast<int>(readWhole(change, "unit")) };
        if (!meter.valid())
            bad("A meter of " + std::to_string(meter.beats) + "/" + std::to_string(meter.unit) + " is not one CygnusX2 knows.");
        project.time.meters.set(std::max<std::int64_t>(readWhole(change, "bar"), 0), meter);
    }
    for (const auto& change : readList(time, "tempos"))
        project.time.tempos.set(std::max<Ticks>(readWhole(change, "at"), 0),
                                std::clamp(readNumber(change, "bpm"), TempoMap::slowest, TempoMap::fastest));
    for (const auto& change : readList(time, "keys"))
    {
        const auto key = readKey(change);
        if (!key.valid())
            bad("A key's root is from 0, C, to 11, B.");
        project.time.keys.set(std::max<Ticks>(readWhole(change, "at"), 0), key);
    }

    for (const auto& group : readList(json, "groups"))
        project.groups.push_back(readGroup(group));
    for (const auto& track : readList(json, "tracks"))
        project.tracks.push_back(readTrack(track));
    for (const auto& bus : readList(json, "busses"))
        project.busses.push_back(readBus(bus));
    if (!json["recordings"].isVoid())
        for (const auto& recording : readList(json, "recordings"))
            project.recordings.push_back(readRecording(recording));
    // Added after version 1 was first written: missing means no scenes, and launches wait for the next bar of 4/4.
    if (!json["scenes"].isVoid())
        for (const auto& scene : readList(json, "scenes"))
            project.scenes.push_back(readScene(scene));
    project.launchQuantize = std::max<Ticks>(readWholeOr(json, "launchQuantize", project.launchQuantize), 0);
    project.master.levelDb = readNumber(need(json, "master"), "level");
    project.master.grid = readGrid(need(json, "master"));

    checkProject(project);
    return project;
}

struct OperationWriter
{
    juce::var operator()(const AddTrack& op) const
    {
        return named(op)
            .set("id", idOrNull(Kind::track, op.id))
            .set("kind", text(nameOf(op.kind)))
            .set("index", op.index)
            .set("name", text(op.name))
            .set("instrument", text(op.instrument));
    }
    juce::var operator()(const RemoveTrack& op) const { return named(op).set("id", refText(Ref::track(op.id))); }
    juce::var operator()(const RestoreTrack& op) const { return named(op).set("track", trackJson(op.track)).set("index", op.index); }
    juce::var operator()(const MoveTrack& op) const { return named(op).set("id", refText(Ref::track(op.id))).set("index", op.index); }
    juce::var operator()(const AddGroup& op) const
    {
        return named(op).set("id", idOrNull(Kind::group, op.id)).set("name", text(op.name)).set("parent", idOrNull(Kind::group, op.parent));
    }
    juce::var operator()(const RemoveGroup& op) const { return named(op).set("id", refText(Ref::group(op.id))); }
    juce::var operator()(const RestoreGroup& op) const { return named(op).set("group", groupJson(op.group)).set("index", op.index); }
    juce::var operator()(const AddBus& op) const
    {
        return named(op).set("id", idOrNull(Kind::bus, op.id)).set("index", op.index).set("name", text(op.name));
    }
    juce::var operator()(const RemoveBus& op) const { return named(op).set("id", refText(Ref::bus(op.id))); }
    juce::var operator()(const RestoreBus& op) const { return named(op).set("bus", busJson(op.bus)).set("index", op.index); }
    juce::var operator()(const Set& op) const
    {
        return named(op).set("target", refText(op.target)).set("property", text(op.property)).set("value", valueJson(op.value));
    }
    juce::var operator()(const SetOutput& op) const { return named(op).set("strip", refText(op.strip)).set("to", refText(op.to)); }
    juce::var operator()(const SetSend& op) const
    {
        return named(op).set("strip", refText(op.strip)).set("bus", refText(Ref::bus(op.bus))).set("level", op.levelDb).set("preFader", op.preFader);
    }
    juce::var operator()(const RemoveSend& op) const { return named(op).set("strip", refText(op.strip)).set("bus", refText(Ref::bus(op.bus))); }
    juce::var operator()(const SetMeter& op) const { return named(op).set("bar", whole(op.bar)).set("beats", op.meter.beats).set("unit", op.meter.unit); }
    juce::var operator()(const RemoveMeter& op) const { return named(op).set("bar", whole(op.bar)); }
    juce::var operator()(const SetTempo& op) const { return named(op).set("at", whole(op.at)).set("bpm", op.bpm); }
    juce::var operator()(const RemoveTempo& op) const { return named(op).set("at", whole(op.at)); }
    juce::var operator()(const SetKey& op) const
    {
        return named(op).set("at", whole(op.at)).set("root", op.key.root).set("scale", text(scales()[static_cast<std::size_t>(op.key.scale)].id));
    }
    juce::var operator()(const RemoveKey& op) const { return named(op).set("at", whole(op.at)); }
    juce::var operator()(const AddRecording& op) const { return named(op).set("recording", recordingJson(op.recording)); }
    juce::var operator()(const RemoveRecording& op) const { return named(op).set("id", refText(Ref::recording(op.id))); }
    juce::var operator()(const AddRegion& op) const
    {
        return named(op).set("track", refText(Ref::track(op.track))).set("region", regionJson(op.region)).set("index", op.index);
    }
    juce::var operator()(const RemoveRegion& op) const { return named(op).set("id", refText(Ref::region(op.id))); }
    juce::var operator()(const ReplaceRegion& op) const { return named(op).set("region", regionJson(op.region)); }
    juce::var operator()(const MoveRegion& op) const
    {
        return named(op).set("id", refText(Ref::region(op.id))).set("start", whole(op.start)).set("track", idOrNull(Kind::track, op.track));
    }
    juce::var operator()(const SplitRegion& op) const
    {
        return named(op).set("id", refText(Ref::region(op.id))).set("at", whole(op.at)).set("newId", idOrNull(Kind::region, op.newId));
    }
    juce::var operator()(const AddBlock& op) const { return named(op).set("owner", refText(op.owner)).set("block", blockJson(op.block)); }
    juce::var operator()(const RemoveBlock& op) const { return named(op).set("id", refText(Ref::block(op.id))); }
    juce::var operator()(const Connect& op) const { return named(op).set("owner", refText(op.owner)).set("cable", cableJson(op.cable)); }
    juce::var operator()(const Disconnect& op) const { return named(op).set("owner", refText(op.owner)).set("cable", cableJson(op.cable)); }
    // A new scene or clip, id 0, is written with no id, as a new track is.
    juce::var operator()(const AddScene& op) const
    {
        return named(op).set("id", idOrNull(Kind::scene, op.scene.id)).set("name", text(op.scene.name)).set("index", op.index);
    }
    juce::var operator()(const RemoveScene& op) const { return named(op).set("id", refText(Ref::scene(op.id))); }
    juce::var operator()(const MoveScene& op) const { return named(op).set("id", refText(Ref::scene(op.id))).set("index", op.index); }
    juce::var operator()(const PutClip& op) const
    {
        Object clip;
        clip.set("id", idOrNull(Kind::clip, op.clip.id)).set("scene", refText(Ref::scene(op.clip.scene)));
        writeRegionBody(clip, op.clip.content);
        return named(op).set("track", refText(Ref::track(op.track))).set("clip", clip);
    }
    juce::var operator()(const RemoveClip& op) const { return named(op).set("id", refText(Ref::clip(op.id))); }

    template <typename Op>
    static Object named(const Op& op)
    {
        Object object;
        object.set("op", text(operationName(Operation { op })));
        return object;
    }
};

Operation readOperation(const juce::var& json)
{
    if (!json.isObject())
        bad("An operation is a JSON object.");
    const auto name = readText(json, "op");
    if (name == "add-track")
        return AddTrack { readIdOrNone(json, "id", Kind::track), readTrackKind(json), readIndexOr(json, "index", -1), readTextOr(json, "name", {}),
                          readTextOr(json, "instrument", {}) };
    if (name == "remove-track")
        return RemoveTrack { readId(json, "id", Kind::track) };
    if (name == "restore-track")
        return RestoreTrack { readTrack(need(json, "track")), readIndexOr(json, "index", -1) };
    if (name == "move-track")
        return MoveTrack { readId(json, "id", Kind::track), static_cast<int>(readWhole(json, "index")) };
    if (name == "add-group")
        return AddGroup { readIdOrNone(json, "id", Kind::group), readTextOr(json, "name", {}), readIdOrNone(json, "parent", Kind::group) };
    if (name == "remove-group")
        return RemoveGroup { readId(json, "id", Kind::group) };
    if (name == "restore-group")
        return RestoreGroup { readGroup(need(json, "group")), readIndexOr(json, "index", -1) };
    if (name == "add-bus")
        return AddBus { readIdOrNone(json, "id", Kind::bus), readIndexOr(json, "index", -1), readTextOr(json, "name", {}) };
    if (name == "remove-bus")
        return RemoveBus { readId(json, "id", Kind::bus) };
    if (name == "restore-bus")
        return RestoreBus { readBus(need(json, "bus")), readIndexOr(json, "index", -1) };
    if (name == "set")
        return Set { readRef(json, "target"), readText(json, "property"), readValue(json, "value") };
    if (name == "set-output")
        return SetOutput { readRef(json, "strip"), readRef(json, "to") };
    if (name == "set-send")
        return SetSend { readRef(json, "strip"), readId(json, "bus", Kind::bus), readNumber(json, "level"), readFlag(json, "preFader") };
    if (name == "remove-send")
        return RemoveSend { readRef(json, "strip"), readId(json, "bus", Kind::bus) };
    if (name == "set-meter")
        return SetMeter { readWhole(json, "bar"), { static_cast<int>(readWhole(json, "beats")), static_cast<int>(readWhole(json, "unit")) } };
    if (name == "remove-meter")
        return RemoveMeter { readWhole(json, "bar") };
    if (name == "set-tempo")
        return SetTempo { readWhole(json, "at"), readNumber(json, "bpm") };
    if (name == "remove-tempo")
        return RemoveTempo { readWhole(json, "at") };
    if (name == "set-key")
        return SetKey { readWhole(json, "at"), readKey(json) };
    if (name == "remove-key")
        return RemoveKey { readWhole(json, "at") };
    if (name == "add-recording")
        return AddRecording { readRecording(need(json, "recording")) };
    if (name == "remove-recording")
        return RemoveRecording { readId(json, "id", Kind::recording) };
    if (name == "add-region")
        return AddRegion { readId(json, "track", Kind::track), readRegion(need(json, "region")), readIndexOr(json, "index", -1) };
    if (name == "remove-region")
        return RemoveRegion { readId(json, "id", Kind::region) };
    if (name == "replace-region")
        return ReplaceRegion { readRegion(need(json, "region")) };
    if (name == "move-region")
        return MoveRegion { readId(json, "id", Kind::region), readWhole(json, "start"), readIdOrNone(json, "track", Kind::track) };
    if (name == "split-region")
        return SplitRegion { readId(json, "id", Kind::region), readWhole(json, "at"), readIdOrNone(json, "newId", Kind::region) };
    if (name == "add-block")
    {
        // A new block may come without an id.
        const auto& block = need(json, "block");
        return AddBlock { readRef(json, "owner"), { readIdOrNone(block, "id", Kind::block), readText(block, "kind"), readSettings(block, "settings") } };
    }
    if (name == "remove-block")
        return RemoveBlock { readId(json, "id", Kind::block) };
    if (name == "connect")
        return Connect { readRef(json, "owner"), readCable(need(json, "cable")) };
    if (name == "disconnect")
        return Disconnect { readRef(json, "owner"), readCable(need(json, "cable")) };
    if (name == "add-scene")
        return AddScene { { readIdOrNone(json, "id", Kind::scene), readTextOr(json, "name", {}) }, readIndexOr(json, "index", -1) };
    if (name == "remove-scene")
        return RemoveScene { readId(json, "id", Kind::scene) };
    if (name == "move-scene")
        return MoveScene { readId(json, "id", Kind::scene), static_cast<int>(readWhole(json, "index")) };
    if (name == "put-clip")
    {
        const auto& written = need(json, "clip");
        Clip clip;
        clip.id = readIdOrNone(written, "id", Kind::clip);
        clip.scene = readId(written, "scene", Kind::scene);
        readRegionBody(written, clip.content);
        return PutClip { readId(json, "track", Kind::track), std::move(clip) };
    }
    if (name == "remove-clip")
        return RemoveClip { readId(json, "id", Kind::clip) };
    bad("\"" + name + "\" is not an operation.");
}

} // namespace

juce::var toJson(const Project& project)
{
    juce::Array<juce::var> meters, tempos, keys, groups, tracks, busses;
    for (const auto& change : project.time.meters.list())
        meters.add(Object().set("bar", whole(change.at)).set("beats", change.value.beats).set("unit", change.value.unit));
    for (const auto& change : project.time.tempos.list())
        tempos.add(Object().set("at", whole(change.at)).set("bpm", change.value));
    for (const auto& change : project.time.keys.list())
    {
        Object key;
        key.set("at", whole(change.at)).set("root", change.value.root).set("scale", text(scales()[static_cast<std::size_t>(change.value.scale)].id));
        keys.add(key);
    }
    for (const auto& group : project.groups)
        groups.add(groupJson(group));
    for (const auto& track : project.tracks)
        tracks.add(trackJson(track));
    for (const auto& bus : project.busses)
        busses.add(busJson(bus));

    return Object()
        .set("format", formatName)
        .set("version", formatVersion)
        .set("name", text(project.name))
        .set("nextId", whole(static_cast<std::int64_t>(project.nextId)))
        .set("time", Object().set("meters", meters).set("tempos", tempos).set("keys", keys))
        .set("groups", groups)
        .set("tracks", tracks)
        .set("busses", busses)
        .set("recordings", [&] {
            juce::Array<juce::var> recordings;
            for (const auto& recording : project.recordings)
                recordings.add(recordingJson(recording));
            return recordings;
        }())
        .set("scenes", [&] {
            juce::Array<juce::var> scenes;
            for (const auto& scene : project.scenes)
                scenes.add(sceneJson(scene));
            return scenes;
        }())
        .set("launchQuantize", whole(project.launchQuantize))
        .set("master", Object().set("level", project.master.levelDb).set("grid", gridJson(project.master.grid)));
}

std::variant<Project, Error> projectFromJson(const juce::var& json)
{
    try
    {
        return readProject(json);
    }
    catch (const Bad& problem)
    {
        return problem.error;
    }
}

juce::var toJson(const Operation& operation)
{
    return std::visit(OperationWriter {}, operation);
}

std::variant<Operation, Error> operationFromJson(const juce::var& json)
{
    try
    {
        return readOperation(json);
    }
    catch (const Bad& problem)
    {
        return problem.error;
    }
}

} // namespace cygnus::files
