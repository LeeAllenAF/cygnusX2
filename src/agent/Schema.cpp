#include "agent/Schema.h"

#include "agent/Json.h"
#include "core/Catalog.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace cygnus::agent {

namespace {

using json::Object;
using json::text;

// Builds a field a property at a time: F("start", Type::whole, "...").need().from(0).
struct F
{
    Field field;

    F(std::string name, Type type, std::string about)
    {
        field.name = std::move(name);
        field.type = type;
        field.about = std::move(about);
    }
    F& need()
    {
        field.required = true;
        return *this;
    }
    F& orNull()
    {
        field.nullable = true;
        return *this;
    }
    F& of(const Shape& shape)
    {
        field.shape = &shape;
        return *this;
    }
    F& items(Type type)
    {
        field.items = type;
        return *this;
    }
    F& oneOf(std::vector<std::string> choices)
    {
        field.choices = std::move(choices);
        return *this;
    }
    F& like(std::string pattern)
    {
        field.pattern = std::move(pattern);
        return *this;
    }
    F& from(double lowest)
    {
        field.minimum = lowest;
        return *this;
    }
    F& to(double highest)
    {
        field.maximum = highest;
        return *this;
    }
    operator Field() const { return field; }
};

std::string idPattern(std::string_view kinds)
{
    return "^(" + std::string { kinds } + "):[1-9][0-9]*$";
}

std::string listOf(const std::vector<std::string_view>& words)
{
    std::string out;
    for (const auto& word : words)
        out += (out.empty() ? "" : ", ") + std::string { word };
    return out;
}

std::vector<std::string> trackKinds()
{
    return { std::string { nameOf(TrackKind::instrument) }, std::string { nameOf(TrackKind::audio) } };
}

template <typename Modules>
std::vector<std::string_view> kindsOf(const Modules& modules)
{
    std::vector<std::string_view> kinds;
    for (const auto& module : modules)
        kinds.push_back(module.kind);
    return kinds;
}

std::vector<std::string> blockKinds()
{
    std::vector<std::string> kinds;
    for (const auto& module : blockCatalog())
        kinds.emplace_back(module.kind);
    return kinds;
}

const std::string ownerPattern = "^(master|(track|bus):[1-9][0-9]*)$";

// The objects operations carry, as the project's writer writes them (src/files/ProjectJson.cpp).
struct Shapes
{
    Shape note, newRegion, region, send, strip, track, group, bus, newRecording, end, cable, newBlock, block, grid, newClip, clip;

    Shapes()
    {
        note.fields = {
            F("at", Type::whole, "When it starts, in ticks from the region's start").need().from(0),
            F("length", Type::whole, "How long it lasts, in ticks").need().from(1),
            F("number", Type::whole, "Its MIDI note number: 60 is middle C").need().from(0).to(127),
            F("velocity", Type::number, "How hard it is played: above 0, up to 1").need().from(0).to(1),
        };
        const auto regionFields = [this](bool idNeeded) {
            F id("id", Type::text, idNeeded ? "Its id" : "Its id; leave it out for a new one");
            id.like(idPattern("region"));
            if (idNeeded)
                id.need();
            return std::vector<Field> {
                id,
                F("name", Type::text, "Its name; left out, the recording's or the track's"),
                F("start", Type::whole, "Where it starts on the song's time line, in ticks: 960 a quarter note").need().from(0),
                F("gain", Type::number, "Its gain in dB, from -120 to 24; 0 if left out"),
                F("length", Type::whole, "Notes: how long it lasts, in ticks").from(1),
                F("notes", Type::list, "Notes: what it plays, in the order they start, each inside it").items(Type::object).of(note),
                refField("recording", Kind::recording, "Audio: the recording it plays", false),
                F("offset", Type::whole, "Audio: where in the recording it starts, in frames").from(0),
                F("frames", Type::whole, "Audio: how long it plays, in frames of the recording").from(1),
                F("fadeIn", Type::whole, "Audio: its fade in, in frames").from(0),
                F("fadeOut", Type::whole, "Audio: its fade out, in frames").from(0),
                F("reversed", Type::flag, "Audio: whether it plays backwards"),
            };
        };
        newRegion.fields = regionFields(false);
        region.fields = regionFields(true);

        // A grid's blocks and cables. Block null, or left out, is the grid itself.
        end.fields = {
            F("block", Type::text, "The block; null for the grid itself: its input points as a start, its output as an end")
                .orNull()
                .like(idPattern("block")),
            F("port", Type::whole, "Which of its ports, from 0: the block's outputs as a start, its inputs as an end; the grid's input points as a start, 0 as an end")
                .need()
                .from(0),
        };
        cable.fields = {
            F("from", Type::object, "Where the sound or modulation comes from").need().of(end),
            F("to", Type::object, "Where it goes").need().of(end),
        };
        const auto blockFields = [this](bool idNeeded) {
            F id("id", Type::text, idNeeded ? "Its id" : "Its id; null or left out for a new one");
            id.like(idPattern("block"));
            if (idNeeded)
                id.need();
            else
                id.orNull();
            return std::vector<Field> {
                id,
                F("kind", Type::text, "What it is, from the catalog: describe lists each with its settings and ports").need().oneOf(blockKinds()),
                F("settings", Type::numbers, "Its settings by name, in their units; those left out are at their standard"),
            };
        };
        newBlock.fields = blockFields(false);
        block.fields = blockFields(true);
        grid.fields = {
            F("blocks", Type::list, "Its blocks").items(Type::object).of(block),
            F("cables", Type::list, "Its cables. With none, every input point goes straight to the output").items(Type::object).of(cable),
        };

        // A clip: its scene, and a region's fields for what it plays, from 0.
        const auto clipFields = [this](bool idNeeded) {
            F id("id", Type::text, idNeeded ? "Its id" : "Its id; null or left out for a new one, or the id of the clip in that slot to change it");
            id.like(idPattern("clip"));
            if (idNeeded)
                id.need();
            else
                id.orNull();
            return std::vector<Field> {
                id,
                refField("scene", Kind::scene, "The scene whose slot it goes in"),
                F("name", Type::text, "Its name; left out, the recording's or the track's"),
                F("gain", Type::number, "Its gain in dB, from -120 to 24; 0 if left out"),
                F("length", Type::whole, "Notes: how long it lasts before it loops, in ticks").from(1),
                F("notes", Type::list, "Notes: what it plays, in the order they start, each inside it").items(Type::object).of(note),
                refField("recording", Kind::recording, "Audio: the recording it plays", false),
                F("offset", Type::whole, "Audio: where in the recording it starts, in frames").from(0),
                F("frames", Type::whole, "Audio: how long it plays before it loops, in frames of the recording").from(1),
                F("fadeIn", Type::whole, "Audio: its fade in, in frames, each time round").from(0),
                F("fadeOut", Type::whole, "Audio: its fade out, in frames, each time round").from(0),
                F("reversed", Type::flag, "Audio: whether it plays backwards"),
            };
        };
        newClip.fields = clipFields(false);
        clip.fields = clipFields(true);

        send.fields = {
            refField("bus", Kind::bus, "The bus it sends to"),
            F("level", Type::number, "Its level in dB").need(),
            F("preFader", Type::flag, "Whether it leaves before the fader").need(),
        };
        strip.fields = {
            F("level", Type::number, "Its level in dB, from -120 to 6").need(),
            F("pan", Type::number, "Its pan, from -1, left, to 1, right").need(),
            F("mute", Type::flag, "Whether it is muted").need(),
            F("solo", Type::flag, "Whether it is soloed").need(),
            F("output", Type::text, "Where its sound goes: \"master\" or a bus").need().like("^(master|bus:[1-9][0-9]*)$"),
            F("sends", Type::list, "Its sends to busses").need().items(Type::object).of(send),
        };
        track.fields = {
            refField("id", Kind::track, "Its id"),
            F("kind", Type::text, "What it plays").need().oneOf(trackKinds()),
            F("name", Type::text, "Its name").need(),
            F("instrument", Type::text, "Its instrument's id, or \"\" for none"),
            F("instrumentSettings", Type::numbers, "Its instrument's settings by name; those left out are at their standard"),
            F("grid", Type::object, "Its grid of effects").of(grid),
            F("colour", Type::whole, "Its colour, 0xRRGGBB as a number").need().from(0).to(0xFFFFFF),
            F("group", Type::text, "The group it is filed in, or null").orNull().like(idPattern("group")),
            F("strip", Type::object, "Its place in the mixer").need().of(strip),
            F("regions", Type::list, "Its regions on the song's lane").items(Type::object).of(region),
            F("clips", Type::list, "Its clips in the live view, at most one in each scene").items(Type::object).of(clip),
            F("input", Type::whole, "Audio: the first input it records, from 0").from(0),
            F("inputChannels", Type::whole, "Audio: how many inputs it records, 1 or 2").from(1).to(2),
            F("armed", Type::flag, "Whether it records when recording starts"),
            F("monitor", Type::flag, "Audio: whether it plays its input while armed"),
        };
        group.fields = {
            refField("id", Kind::group, "Its id"),
            F("name", Type::text, "Its name").need(),
            F("colour", Type::whole, "Its colour, 0xRRGGBB as a number").need().from(0).to(0xFFFFFF),
            F("parent", Type::text, "The group it is in, or null").orNull().like(idPattern("group")),
            F("folded", Type::flag, "Whether it is folded in the track list").need(),
        };
        bus.fields = {
            refField("id", Kind::bus, "Its id"),
            F("name", Type::text, "Its name").need(),
            F("colour", Type::whole, "Its colour, 0xRRGGBB as a number").need().from(0).to(0xFFFFFF),
            F("strip", Type::object, "Its place in the mixer").need().of(strip),
            F("grid", Type::object, "Its grid of effects").of(grid),
        };
        newRecording.fields = {
            refField("id", Kind::recording, "Its id; leave it out for a new one", false),
            F("name", Type::text, "Its name").need(),
            F("file", Type::text, "Its file's name in the project's audio folder, with no folder").need(),
            F("channels", Type::whole, "1 to 8").need().from(1).to(8),
            F("sampleRate", Type::number, "Its sample rate, from 8000 to 384000").need().from(8000).to(384000),
            F("frames", Type::whole, "How long it is, in frames").need().from(0),
        };
    }
};

const Shapes& shapes()
{
    static const Shapes made;
    return made;
}

Field place(std::string about)
{
    return F("index", Type::whole, std::move(about)).from(-1);
}

// Every operation, in the order of the Operation variant. The examples suit a project with track:1 (test-synth, with
// region:2 of notes and a send to bus:4), track:3 (audio, with region:7 playing recording:6), bus:4 (a delay, block:9, on
// its grid, cabled in and out), group:5, recording:8 unused, scene:10 with clip:11 of notes on track:1, a meter change at
// bar 4, a tempo change at tick 7680 and a key change at tick 3840: tests/agent_rig.h makes it.
std::vector<OperationSchema> makeOperations()
{
    const auto& s = shapes();
    const auto instruments = "Its instrument: " + listOf(kindsOf(instrumentCatalog())) + "; left out for none";
    const auto anything = "^(project|master|(track|group|bus|recording|region|block|scene|clip):[1-9][0-9]*)$";
    const auto owner = F("owner", Type::text, "The track, bus or master whose grid it is").need().like(ownerPattern);
    return {
        { "add-track", "Adds a track. Give it an id (the project's nextId) to add its regions in the same step.",
          { { refField("id", Kind::track, "Its id; left out, the next free one", false), F("kind", Type::text, "What it plays").need().oneOf(trackKinds()),
              place("Its place in the track list, from 0; -1 or left out for the end"), F("name", Type::text, "Its name; left out, one from its kind"),
              F("instrument", Type::text, instruments) } },
          R"({"op": "add-track", "kind": "instrument", "name": "Bass", "instrument": "test-synth"})" },
        { "remove-track", "Takes a track away, with its regions.", { { refField("id", Kind::track, "The track") } },
          R"({"op": "remove-track", "id": "track:3"})" },
        { "restore-track", "Puts a removed track back whole: what undo does to remove-track.",
          { { F("track", Type::object, "The whole track, as the project shows it").need().of(s.track), place("Its place in the track list; -1 for the end") } },
          R"({"op": "restore-track", "track": {"id": "track:20", "kind": "instrument", "name": "Lead", "instrument": "test-synth", "colour": 4243415,
             "strip": {"level": 0, "pan": 0, "mute": false, "solo": false, "output": "master", "sends": []}}})" },
        { "move-track", "Moves a track to another place in the track list.",
          { { refField("id", Kind::track, "The track"), F("index", Type::whole, "Its new place, from 0").need().from(0) } },
          R"({"op": "move-track", "id": "track:3", "index": 0})" },
        { "add-group", "Adds a group, a folder in the track list. It carries no sound.",
          { { refField("id", Kind::group, "Its id; left out, the next free one", false), F("name", Type::text, "Its name"),
              F("parent", Type::text, "The group it goes in; left out for none").orNull().like(idPattern("group")) } },
          R"({"op": "add-group", "name": "Keys"})" },
        { "remove-group", "Takes a group away. What was in it moves to the group it was in.", { { refField("id", Kind::group, "The group") } },
          R"({"op": "remove-group", "id": "group:5"})" },
        { "restore-group", "Puts a removed group back: what undo does to remove-group.",
          { { F("group", Type::object, "The whole group").need().of(s.group), place("Its place among the groups; -1 for the end") } },
          R"({"op": "restore-group", "group": {"id": "group:20", "name": "Keys", "colour": 16757575, "folded": false}})" },
        { "add-bus", "Adds a bus, a path for sound that tracks send or output to.",
          { { refField("id", Kind::bus, "Its id; left out, the next free one", false), place("Its place in the mixer; -1 or left out for the end"),
              F("name", Type::text, "Its name") } },
          R"({"op": "add-bus", "name": "Delay"})" },
        { "remove-bus", "Takes a bus away. Strips that output to it output to the master; sends to it go.", { { refField("id", Kind::bus, "The bus") } },
          R"({"op": "remove-bus", "id": "bus:4"})" },
        { "restore-bus", "Puts a removed bus back: what undo does to remove-bus.",
          { { F("bus", Type::object, "The whole bus").need().of(s.bus), place("Its place in the mixer; -1 for the end") } },
          R"({"op": "restore-bus", "bus": {"id": "bus:20", "name": "Delay", "colour": 9795021,
             "strip": {"level": -6, "pan": 0, "mute": false, "solo": false, "output": "master", "sends": []}}})" },
        { "set", "Changes one property of one thing, such as a track's level. The properties are listed under \"properties\".",
          { { F("target", Type::text, "What to change: \"master\", \"project\" or an id such as \"track:3\"").need().like(anything),
              F("property", Type::text, "Which property, such as \"level\"").need(), F("value", Type::value, "Its new value, in the property's own units").need() } },
          R"({"op": "set", "target": "track:1", "property": "level", "value": -6.5})" },
        { "set-output", "Sends a track's or a bus's sound to the master or to a bus. Refused if it would come back round.",
          { { F("strip", Type::text, "The track or bus").need().like(idPattern("track|bus")),
              F("to", Type::text, "\"master\" or a bus").need().like("^(master|bus:[1-9][0-9]*)$") } },
          R"({"op": "set-output", "strip": "track:1", "to": "bus:4"})" },
        { "set-send", "Sends a strip's sound to a bus besides its output, or changes a send that is there.",
          { { F("strip", Type::text, "The track or bus that sends").need().like(idPattern("track|bus")), refField("bus", Kind::bus, "The bus it sends to"),
              F("level", Type::number, "The send's level in dB").need(), F("preFader", Type::flag, "Whether it leaves before the fader").need() } },
          R"({"op": "set-send", "strip": "track:3", "bus": "bus:4", "level": -12.0, "preFader": false})" },
        { "remove-send", "Takes a send away.",
          { { F("strip", Type::text, "The track or bus that sends").need().like(idPattern("track|bus")), refField("bus", Kind::bus, "The bus it sends to") } },
          R"({"op": "remove-send", "strip": "track:1", "bus": "bus:4"})" },
        { "set-meter", "Puts a time signature at the start of a bar, in place of one there.",
          { { F("bar", Type::whole, "The bar, counted from 0").need().from(0), F("beats", Type::whole, "Beats to the bar: the upper number").need().from(1).to(64),
              F("unit", Type::whole, "The beat's unit, the lower number: 1, 2, 4, 8, 16 or 32").need().from(1).to(32) } },
          R"({"op": "set-meter", "bar": 8, "beats": 7, "unit": 8})" },
        { "remove-meter", "Takes away the change of meter at a bar. The one at bar 0 stays.",
          { { F("bar", Type::whole, "The bar, counted from 0").need().from(1) } }, R"({"op": "remove-meter", "bar": 4})" },
        { "set-tempo", "Puts a tempo at a position, in place of one there.",
          { { F("at", Type::whole, "Where, in ticks").need().from(0), F("bpm", Type::number, "Quarter notes a minute").need().from(20).to(999) } },
          R"({"op": "set-tempo", "at": 0, "bpm": 96})" },
        { "remove-tempo", "Takes away the change of tempo at a position. The one at 0 stays.",
          { { F("at", Type::whole, "Where, in ticks").need().from(1) } }, R"({"op": "remove-tempo", "at": 7680})" },
        { "set-key", "Puts a key at a position, in place of one there.",
          { { F("at", Type::whole, "Where, in ticks").need().from(0), F("root", Type::whole, "Its root: 0 for C to 11 for B").need().from(0).to(11),
              F("scale", Type::text, "Its scale's id, such as \"major\" or \"dorian\"; listed under \"scales\"").need() } },
          R"({"op": "set-key", "at": 0, "root": 2, "scale": "dorian"})" },
        { "remove-key", "Takes away the change of key at a position. The one at 0 stays.",
          { { F("at", Type::whole, "Where, in ticks").need().from(1) } }, R"({"op": "remove-key", "at": 3840})" },
        { "add-recording", "Puts a recording into the project's pool. Its file must already be in the project's audio folder.",
          { { F("recording", Type::object, "The recording").need().of(s.newRecording) } },
          R"({"op": "add-recording", "recording": {"name": "Vocal", "file": "vocal.wav", "channels": 1, "sampleRate": 48000, "frames": 96000}})" },
        { "remove-recording", "Takes a recording out of the pool; refused while a region plays it. Its file stays.",
          { { refField("id", Kind::recording, "The recording") } }, R"({"op": "remove-recording", "id": "recording:8"})" },
        { "add-region", "Puts a region on a track's lane: notes on an instrument track, a stretch of a recording on an audio track.",
          { { refField("track", Kind::track, "The track"), F("region", Type::object, "The region").need().of(s.newRegion),
              place("Its place among the track's regions; -1 or left out for the end") } },
          R"({"op": "add-region", "track": "track:1", "region": {"start": 3840, "length": 3840, "notes": [
             {"at": 0, "length": 480, "number": 48, "velocity": 0.9}, {"at": 960, "length": 480, "number": 55, "velocity": 0.7}]}})" },
        { "remove-region", "Takes a region off its track.", { { refField("id", Kind::region, "The region") } },
          R"({"op": "remove-region", "id": "region:2"})" },
        { "replace-region", "Puts a whole region in place of the one with its id: new notes, a trim.",
          { { F("region", Type::object, "The region as it should be").need().of(s.region) } },
          R"({"op": "replace-region", "region": {"id": "region:2", "start": 0, "length": 1920, "notes": [{"at": 0, "length": 960, "number": 60, "velocity": 0.8}]}})" },
        { "move-region", "Moves a region along the time line, and to another track of the same kind if one is given.",
          { { refField("id", Kind::region, "The region"), F("start", Type::whole, "Its new start, in ticks").need().from(0),
              F("track", Type::text, "The track it goes to; left out for the one it is on").orNull().like(idPattern("track")) } },
          R"({"op": "move-region", "id": "region:2", "start": 7680})" },
        { "split-region", "Cuts a region in two. The part after the cut becomes a new region.",
          { { refField("id", Kind::region, "The region"), F("at", Type::whole, "Where to cut, in ticks on the song's time line").need().from(1),
              F("newId", Type::text, "The new region's id; left out, the next free one").orNull().like(idPattern("region")) } },
          R"({"op": "split-region", "id": "region:2", "at": 1920})" },
        { "add-block", "Puts an effect or a source of modulation on the grid of a track, a bus or the master. It does nothing until cables "
                       "join it: a grid with no cables plays straight through.",
          { { owner, F("block", Type::object, "The block").need().of(s.newBlock) } },
          R"({"op": "add-block", "owner": "track:1", "block": {"kind": "delay", "settings": {"time": 375, "mix": 0.25}}})" },
        { "remove-block", "Takes a block off its grid, with every cable that touches it.", { { refField("id", Kind::block, "The block") } },
          R"({"op": "remove-block", "id": "block:9"})" },
        { "connect", "Joins two ports on a grid with a cable: audio to audio, modulation to modulation. Refused if they are joined "
                     "already or if sound would come back round. Once a grid has a cable, only cables carry its sound.",
          { { owner, F("cable", Type::object, "The cable").need().of(s.cable) } },
          R"({"op": "connect", "owner": "bus:4", "cable": {"from": {"block": null, "port": 0}, "to": {"block": null, "port": 0}}})" },
        { "disconnect", "Takes a cable away.", { { owner, F("cable", Type::object, "The cable, as it is").need().of(s.cable) } },
          R"({"op": "disconnect", "owner": "bus:4", "cable": {"from": {"block": "block:9", "port": 0}, "to": {"block": null, "port": 0}}})" },
        { "add-scene", "Adds a row to the live view.",
          { { refField("id", Kind::scene, "Its id; left out, the next free one", false), F("name", Type::text, "Its name; left out, \"Scene N\""),
              place("Its place among the scenes, from 0; -1 or left out for the end") } },
          R"({"op": "add-scene", "name": "Chorus"})" },
        { "remove-scene", "Takes a row of the live view away, with every clip in it.", { { refField("id", Kind::scene, "The scene") } },
          R"({"op": "remove-scene", "id": "scene:10"})" },
        { "move-scene", "Moves a row of the live view to another place.",
          { { refField("id", Kind::scene, "The scene"), F("index", Type::whole, "Its new place, from 0").need().from(0) } },
          R"({"op": "move-scene", "id": "scene:10", "index": 0})" },
        { "put-clip", "Puts a clip in a track's slot in a scene, in place of what is there: notes on an instrument track, a stretch of "
                      "a recording on an audio track. It loops while it plays.",
          { { refField("track", Kind::track, "The track"), F("clip", Type::object, "The clip").need().of(s.newClip) } },
          R"({"op": "put-clip", "track": "track:3", "clip": {"scene": "scene:10", "recording": "recording:6", "offset": 0, "frames": 24000}})" },
        { "remove-clip", "Takes a clip out of its slot.", { { refField("id", Kind::clip, "The clip") } }, R"({"op": "remove-clip", "id": "clip:11"})" },
    };
}

std::string_view typeName(Type type)
{
    switch (type)
    {
        case Type::text: return "text";
        case Type::whole: return "whole number";
        case Type::number: return "number";
        case Type::flag: return "true or false";
        case Type::value: return "text, number, or true or false";
        case Type::note: return "note number or name";
        case Type::object: return "object";
        case Type::list: return "list";
        case Type::operation: return "operation";
        case Type::numbers: return "object of numbers";
    }
    return "?";
}

juce::var typeSchema(Type type, const Field* field);

juce::var objectSchema(const Shape& shape, const juce::var& extraProperties = {}, const juce::Array<juce::var>& extraRequired = {})
{
    auto* properties = new juce::DynamicObject();
    juce::Array<juce::var> required = extraRequired;
    if (auto* extra = extraProperties.getDynamicObject())
        for (const auto& property : extra->getProperties())
            properties->setProperty(property.name, property.value);
    for (const auto& field : shape.fields)
    {
        properties->setProperty(text(field.name), typeSchema(field.type, &field));
        if (field.required)
            required.add(text(field.name));
    }
    Object schema;
    schema.set("type", "object").set("properties", juce::var(properties));
    if (!required.isEmpty())
        schema.set("required", required);
    schema.set("additionalProperties", false);
    return schema;
}

juce::var typeSchema(Type type, const Field* field)
{
    auto* schema = new juce::DynamicObject();
    const juce::var result(schema);
    const auto nullable = field != nullptr && field->nullable;
    const auto jsonType = [&](const char* name) {
        if (nullable)
            schema->setProperty("type", juce::Array<juce::var> { name, "null" });
        else
            schema->setProperty("type", name);
    };
    switch (type)
    {
        case Type::text: jsonType("string"); break;
        case Type::whole: jsonType("integer"); break;
        case Type::number: jsonType("number"); break;
        case Type::flag: jsonType("boolean"); break;
        case Type::value: schema->setProperty("type", juce::Array<juce::var> { "string", "number", "boolean" }); break;
        case Type::note: schema->setProperty("type", juce::Array<juce::var> { "integer", "string" }); break;
        case Type::object:
        {
            const auto object = objectSchema(field != nullptr && field->shape != nullptr ? *field->shape : Shape {});
            for (const auto& property : object.getDynamicObject()->getProperties())
                schema->setProperty(property.name, property.value);
            break;
        }
        case Type::list:
        {
            schema->setProperty("type", "array");
            if (field != nullptr)
            {
                Field item;
                item.type = field->items;
                item.shape = field->shape;
                schema->setProperty("items", typeSchema(field->items, &item));
            }
            break;
        }
        case Type::operation:
        {
            // Named, not spelled out: every operation's full schema made the tool list some 30 KB that agents carry in every
            // conversation. Each is checked here as fully, and describe gives its fields and an example.
            juce::Array<juce::var> names;
            for (const auto& operation : operationSchemas())
                names.add(text(operation.name));
            schema->setProperty("type", "object");
            schema->setProperty("properties", Object().set("op", Object().set("type", "string").set("enum", names)));
            schema->setProperty("required", juce::Array<juce::var> { "op" });
            break;
        }
        case Type::numbers:
            jsonType("object");
            schema->setProperty("additionalProperties", Object().set("type", "number"));
            break;
    }
    if (field != nullptr)
    {
        if (!field->about.empty())
            schema->setProperty("description", text(field->about));
        if (!field->choices.empty())
        {
            juce::Array<juce::var> words;
            for (const auto& word : field->choices)
                words.add(text(word));
            schema->setProperty("enum", words);
        }
        if (!field->pattern.empty())
            schema->setProperty("pattern", text(field->pattern));
        if (field->minimum)
            schema->setProperty("minimum", *field->minimum);
        if (field->maximum)
            schema->setProperty("maximum", *field->maximum);
    }
    return result;
}

std::string numberText(double number)
{
    if (number == std::floor(number) && std::abs(number) < 1e15)
        return std::to_string(static_cast<long long>(number));
    return juce::String(number).toStdString();
}

Error problem(std::string code, const std::string& where, const std::string& message)
{
    return { std::move(code), where.empty() ? message : where + ": " + message };
}

std::string keysOf(const Shape& shape, bool withOp)
{
    std::string keys = withOp ? "op" : "";
    for (const auto& field : shape.fields)
        keys += (keys.empty() ? "" : ", ") + field.name;
    return keys;
}

std::optional<Error> checkObject(const juce::var& value, const Shape& shape, const std::string& where, bool withOp);

std::optional<Error> checkValue(const juce::var& value, Type type, const Field* field, const std::string& where)
{
    const auto wrong = [&](const std::string& wanted) { return problem("bad-value", where, "should be " + wanted + "."); };
    switch (type)
    {
        case Type::text:
            if (!value.isString())
                return wrong("text");
            if (field != nullptr && !field->choices.empty()
                && std::find(field->choices.begin(), field->choices.end(), json::str(value)) == field->choices.end())
            {
                std::string words;
                for (const auto& word : field->choices)
                    words += (words.empty() ? "\"" : ", \"") + word + "\"";
                return problem("bad-value", where, "should be one of " + words + ", not \"" + json::str(value) + "\".");
            }
            return std::nullopt;
        case Type::whole:
        case Type::number:
        {
            if (type == Type::whole ? !json::asWhole(value).has_value() : !json::isNumber(value))
                return wrong(type == Type::whole ? "a whole number" : "a number");
            const auto number = static_cast<double>(value);
            if (field != nullptr && ((field->minimum && number < *field->minimum) || (field->maximum && number > *field->maximum)))
            {
                const auto range = field->minimum && field->maximum ? "from " + numberText(*field->minimum) + " to " + numberText(*field->maximum)
                                   : field->minimum                ? "at least " + numberText(*field->minimum)
                                                                   : "at most " + numberText(*field->maximum);
                return problem("out-of-range", where, "should be " + range + ", not " + numberText(number) + ".");
            }
            return std::nullopt;
        }
        case Type::flag:
            return value.isBool() ? std::optional<Error> {} : wrong("true or false");
        case Type::value:
            return value.isString() || value.isBool() || json::isNumber(value) ? std::optional<Error> {} : wrong("text, a number, or true or false");
        case Type::note:
            return noteNumber(value) ? std::optional<Error> {} : wrong("a note: a number from 0 to 127, or a name such as \"C4\" or \"F#2\"");
        case Type::object:
            return checkObject(value, field != nullptr && field->shape != nullptr ? *field->shape : Shape {}, where, false);
        case Type::list:
        {
            const auto* list = value.getArray();
            if (list == nullptr)
                return wrong("a list");
            for (int i = 0; i < list->size(); ++i)
            {
                Field item;
                item.type = field != nullptr ? field->items : Type::object;
                item.shape = field != nullptr ? field->shape : nullptr;
                if (auto bad = checkValue(list->getReference(i), item.type, &item, where + "[" + std::to_string(i) + "]"))
                    return bad;
            }
            return std::nullopt;
        }
        case Type::numbers:
        {
            const auto* object = value.getDynamicObject();
            if (object == nullptr || value.isArray())
                return wrong("an object of numbers by name");
            for (const auto& property : object->getProperties())
                if (!json::isNumber(property.value))
                    return problem("bad-value", where + "." + property.name.toString().toStdString(), "should be a number.");
            return std::nullopt;
        }
        case Type::operation:
        {
            if (!value.isObject())
                return wrong("an operation: an object with \"op\"");
            const auto& name = value["op"];
            if (!name.isString())
                return problem("missing", where, "says no \"op\": which operation it is.");
            const auto* operation = operationSchema(json::str(name));
            if (operation == nullptr)
            {
                std::string names;
                for (const auto& known : operationSchemas())
                    names += (names.empty() ? "" : ", ") + known.name;
                return problem("bad-value", where, "\"" + json::str(name) + "\" is not an operation. They are: " + names + ".");
            }
            return checkObject(value, operation->shape, where.empty() ? operation->name : where + " (" + operation->name + ")", true);
        }
    }
    return std::nullopt;
}

std::optional<Error> checkObject(const juce::var& value, const Shape& shape, const std::string& where, bool withOp)
{
    const auto* object = value.getDynamicObject();
    if (object == nullptr || value.isArray())
        return problem("bad-value", where, "should be an object.");
    for (const auto& property : object->getProperties())
    {
        const auto key = property.name.toString().toStdString();
        if (withOp && key == "op")
            continue;
        if (shape.find(key) == nullptr)
        {
            const auto keys = keysOf(shape, withOp);
            return problem("unknown-key", where, "\"" + key + "\" is not a key here. " + (keys.empty() ? "It takes none." : "The keys are " + keys + "."));
        }
    }
    for (const auto& field : shape.fields)
    {
        const auto& found = value[juce::Identifier(text(field.name))];
        const auto at = where.empty() ? field.name : where + "." + field.name;
        if (found.isVoid())
        {
            if (field.required)
                return problem("missing", at, "is needed: " + field.about + ".");
            continue;
        }
        if (auto bad = checkValue(found, field.type, &field, at))
            return bad;
    }
    return std::nullopt;
}

juce::var portsJson(const std::vector<PortInfo>& ports)
{
    juce::Array<juce::var> list;
    for (const auto& port : ports)
        list.add(Object()
                     .set("name", text(port.name))
                     .set("signal", port.signal == PortSignal::audio ? "audio" : "modulation")
                     .set("channels", port.channels));
    return list;
}

// An instrument or a block as the catalog has it, for describe.
juce::var moduleJson(const ModuleInfo& module, const std::vector<PortInfo>& outputs)
{
    juce::Array<juce::var> settings;
    for (const auto& setting : module.settings)
    {
        Object entry;
        entry.set("name", text(setting.name)).set("unit", text(setting.unit)).set("low", setting.low).set("high", setting.high)
            .set("standard", setting.standard).set("about", text(setting.about));
        if (setting.whole)
            entry.set("whole", true);
        if (setting.shapesOutputs)
            entry.set("shapesOutputs", true);
        settings.add(entry);
    }
    Object entry;
    entry.set("kind", text(module.kind)).set("name", text(module.name)).set("about", text(module.about)).set("settings", settings);
    if (!module.inputs.empty())
        entry.set("inputs", portsJson(module.inputs));
    entry.set("outputs", portsJson(outputs));
    return entry;
}

juce::var fieldsJson(const Shape& shape)
{
    juce::Array<juce::var> fields;
    for (const auto& field : shape.fields)
    {
        Object entry;
        entry.set("name", text(field.name)).set("type", text(typeName(field.type))).set("required", field.required).set("about", text(field.about));
        if (field.type == Type::list)
            entry.set("items", text(typeName(field.items)));
        if (field.nullable)
            entry.set("nullable", true);
        if (!field.choices.empty())
        {
            juce::Array<juce::var> words;
            for (const auto& word : field.choices)
                words.add(text(word));
            entry.set("choices", words);
        }
        if (field.minimum)
            entry.set("minimum", *field.minimum);
        if (field.maximum)
            entry.set("maximum", *field.maximum);
        if (field.shape != nullptr)
            entry.set("fields", fieldsJson(*field.shape));
        fields.add(entry);
    }
    return fields;
}

} // namespace

const Field* Shape::find(std::string_view name) const
{
    const auto found = std::find_if(fields.begin(), fields.end(), [&](const Field& field) { return field.name == name; });
    return found == fields.end() ? nullptr : &*found;
}

const std::vector<OperationSchema>& operationSchemas()
{
    static const std::vector<OperationSchema> made = makeOperations();
    return made;
}

const OperationSchema* operationSchema(std::string_view name)
{
    const auto& all = operationSchemas();
    const auto found = std::find_if(all.begin(), all.end(), [&](const OperationSchema& operation) { return operation.name == name; });
    return found == all.end() ? nullptr : &*found;
}

Field refField(std::string name, Kind kind, std::string about, bool required)
{
    F field(std::move(name), Type::text, std::move(about));
    field.like(idPattern(nameOf(kind)));
    if (required)
        field.need();
    return field;
}

Field authorField()
{
    return F("author", Type::text, "Which agent asks, such as \"bandmate\": its changes are its own to take back. \"port\" if left out");
}

juce::var jsonSchema(const Shape& shape)
{
    return objectSchema(shape);
}

juce::var jsonSchema(const OperationSchema& operation)
{
    const auto op = Object().set("const", text(operation.name));
    auto schema = objectSchema(operation.shape, Object().set("op", op), { "op" });
    schema.getDynamicObject()->setProperty("title", text(operation.name));
    schema.getDynamicObject()->setProperty("description", text(operation.about));
    return schema;
}

std::optional<Error> check(const juce::var& value, const Shape& shape)
{
    return checkObject(value, shape, {}, false);
}

std::optional<int> noteNumber(const juce::var& value)
{
    if (const auto number = json::asWhole(value))
        return *number >= 0 && *number <= 127 ? std::optional<int> { static_cast<int>(*number) } : std::nullopt;
    if (!value.isString())
        return std::nullopt;
    const auto name = json::str(value);
    if (name.empty())
        return std::nullopt;
    constexpr int steps[] = { 9, 11, 0, 2, 4, 5, 7 }; // A B C D E F G
    const auto letter = std::toupper(static_cast<unsigned char>(name[0]));
    if (letter < 'A' || letter > 'G')
        return std::nullopt;
    int note = steps[letter - 'A'];
    std::size_t at = 1;
    if (at < name.size() && (name[at] == '#' || name[at] == 'b'))
        note += name[at++] == '#' ? 1 : -1;
    const auto octave = name.substr(at);
    if (octave.empty() || octave.size() > 2 || (octave[0] != '-' && !std::isdigit(static_cast<unsigned char>(octave[0])))
        || (octave.size() == 2 && !std::isdigit(static_cast<unsigned char>(octave[1]))) || octave == "-")
        return std::nullopt;
    const auto number = (std::stoi(octave) + 1) * 12 + note;
    return number >= 0 && number <= 127 ? std::optional<int> { number } : std::nullopt;
}

const std::vector<std::string_view>& errorCodes()
{
    static const std::vector<std::string_view> codes {
        // Refusals of a change (src/core).
        "not-found", "exists", "bad-value", "out-of-range", "unknown-property", "would-loop", "not-allowed", "in-use",
        "changed-since", "turn-open", "no-turn", "nothing-to-undo", "nothing-to-redo", "nothing-to-take-back", "empty",
        // The port's own.
        "bad-request", "unknown-key", "missing", "busy", "forbidden", "unknown-path", "wrong-method", "too-large", "cannot-replay",
        "unknown-tool", "internal",
    };
    return codes;
}

juce::var describeOperations()
{
    juce::Array<juce::var> operations, properties, instruments, blocks, scaleList, codes;
    for (const auto& operation : operationSchemas())
    {
        std::string ignored;
        operations.add(Object()
                           .set("op", text(operation.name))
                           .set("about", text(operation.about))
                           .set("fields", fieldsJson(operation.shape))
                           .set("example", json::parse(operation.example, ignored).value_or(juce::var())));
    }
    for (const auto& rule : propertyRules())
        properties.add(Object().set("target", text(nameOf(rule.kind))).set("name", text(rule.name)).set("type", text(rule.type)).set("about", text(rule.about)));
    for (const auto& module : instrumentCatalog())
        instruments.add(moduleJson(module, instrumentOutputs(module, {})));
    for (const auto& module : blockCatalog())
        blocks.add(moduleJson(module, module.outputs));
    for (const auto& scale : scales())
        scaleList.add(Object().set("id", text(scale.id)).set("name", text(scale.name)));
    for (const auto& code : errorCodes())
        codes.add(text(code));
    return Object()
        .set("ids", "Everything has an id that never changes, written \"track:3\", \"bus:4\", \"region:7\"; \"master\" and \"project\" are one of "
                    "a kind. Ids come from the project's nextId, shared by every kind.")
        .set("time", "Positions and lengths are in ticks, 960 a quarter note. Bars and beats come from the meter map.")
        .set("grids", "Every track, bus and the master has a grid of blocks joined by cables. A track's grid has an input point for "
                      "each output of its instrument (or one stereo point on an audio track); a bus's and the master's have one. With "
                      "no cables, every point goes straight to the output. A block's settings are set with set on \"block:N\", an "
                      "instrument's with set on its track and \"instrument.<setting>\".")
        .set("operations", operations)
        .set("properties", properties)
        .set("instruments", instruments)
        .set("blocks", blocks)
        .set("scales", scaleList)
        .set("errors", codes);
}

juce::var describeShape(const Shape& shape)
{
    return fieldsJson(shape);
}

std::string helpLines(const Shape& shape, const std::string& indent)
{
    std::string out;
    for (const auto& field : shape.fields)
    {
        out += indent + field.name + "  (" + std::string { typeName(field.type) };
        if (field.type == Type::list)
            out += " of " + std::string { typeName(field.items) } + "s";
        if (field.required)
            out += ", needed";
        if (!field.choices.empty())
        {
            std::string words;
            for (const auto& word : field.choices)
                words += (words.empty() ? "" : " | ") + word;
            out += ": " + words;
        }
        out += ")  " + field.about + "\n";
        if (field.shape != nullptr)
            out += helpLines(*field.shape, indent + "    ");
    }
    return out;
}

} // namespace cygnus::agent
