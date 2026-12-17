#include "agent/Port.h"

#include "agent/Json.h"
#include "agent/Listen.h"
#include "core/Log.h"
#include "core/Version.h"
#include "engine/Render.h"
#include "files/AudioFiles.h"
#include "files/ProjectFiles.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace cygnus::agent {

namespace {

using json::Object;
using json::text;
using json::whole;

constexpr double listenRate = 48000.0;

double tenths(double value)
{
    return std::round(value * 10.0) / 10.0;
}

double thousandths(double value)
{
    return std::round(value * 1000.0) / 1000.0;
}

Reply refusal(std::string code, std::string message, std::string author = {})
{
    return { {}, Error { std::move(code), std::move(message) }, std::move(author) };
}

// What an applied operation made, if anything: it goes back to the agent, so it can name it next.
std::optional<Ref> made(const Operation& operation)
{
    if (const auto* op = std::get_if<AddTrack>(&operation))
        return Ref::track(op->id);
    if (const auto* op = std::get_if<AddGroup>(&operation))
        return Ref::group(op->id);
    if (const auto* op = std::get_if<AddBus>(&operation))
        return Ref::bus(op->id);
    if (const auto* op = std::get_if<AddRecording>(&operation))
        return Ref::recording(op->recording.id);
    if (const auto* op = std::get_if<AddRegion>(&operation))
        return Ref::region(op->region.id);
    if (const auto* op = std::get_if<SplitRegion>(&operation))
        return Ref::region(op->newId);
    if (const auto* op = std::get_if<AddBlock>(&operation))
        return Ref::block(op->block.id);
    if (const auto* op = std::get_if<AddScene>(&operation))
        return Ref::scene(op->scene.id);
    if (const auto* op = std::get_if<PutClip>(&operation))
        return Ref::clip(op->clip.id);
    return std::nullopt;
}

// A reference of one kind, from text such as "track:3".
std::optional<std::uint64_t> idOf(const juce::var& value, Kind kind)
{
    const auto ref = refFromText(json::str(value));
    return ref && ref->kind == kind ? std::optional { ref->id } : std::nullopt;
}

const Shape& loopShape()
{
    static const Shape shape { {
        Field { .name = "from", .type = Type::whole, .about = "Where the loop starts, in ticks", .required = true, .minimum = 0.0 },
        Field { .name = "to", .type = Type::whole, .about = "Where it ends, in ticks, after `from`", .required = true, .minimum = 1.0 },
        Field { .name = "on", .type = Type::flag, .about = "Whether the transport loops; true if left out" },
    } };
    return shape;
}

const Shape& noteShape()
{
    static const Shape shape { {
        Field { .name = "number", .type = Type::note, .about = "The note: 0 to 127, or a name such as \"C4\" (60, middle C), \"F#2\" or \"Bb3\"", .required = true },
        Field { .name = "velocity", .type = Type::number, .about = "How hard: above 0, up to 1; 0.8 if left out", .minimum = 0.0, .maximum = 1.0 },
        Field { .name = "duration", .type = Type::number, .about = "How long it sounds, in milliseconds, up to 60000; 500 if left out", .minimum = 1.0, .maximum = 60000.0 },
    } };
    return shape;
}

std::vector<Action> makeActions()
{
    const auto author = authorField();
    return {
        { "get_state", "GET", "/state", "Read the state",
          "The project as JSON with its revision, the transport, what each track plays now, and any open turns. Read it first: "
          "ids in it, such as track:3, never change.",
          {}, true, false, nullptr },
        { "apply", "POST", "/apply", "Change the project",
          "Applies operations in order as one step of undo, or refuses them all with an error code and changes nothing. Each "
          "operation's fields and an example are in describe. Returns the new revision, what was made, and the operations as "
          "applied, with new ids filled in.",
          { {
              Field { .name = "operations", .type = Type::list, .about = "The operations, applied in order", .required = true, .items = Type::operation },
              author,
              Field { .name = "label", .type = Type::text, .about = "What the change does, in a few words, for undo and the log" },
              Field { .name = "ifRevision", .type = Type::whole, .about = "Refused with changed-since unless the project is still at this revision",
                      .minimum = 0.0 },
          } },
          false, true, nullptr },
        { "undo", "POST", "/undo", "Undo", "Undoes the newest step, whoever made it, the person included. To take back only your own work, use take_back.",
          { { author } }, false, true, nullptr },
        { "redo", "POST", "/redo", "Redo", "Redoes the step undone last.", { { author } }, false, true, nullptr },
        { "take_back", "POST", "/take-back", "Take back a step or turn",
          "Takes back one author's newest step, or its whole turn if the step was in one, and keeps what others changed since. "
          "By default the asking agent's own. The taking back is itself a step that undo can undo.",
          { { author, Field { .name = "whose", .type = Type::text, .about = "Whose work: an agent's name, \"person\", or \"agent:name\"; the asker's if left out" } } },
          false, true, nullptr },
        { "begin_turn", "", "", "Begin a turn",
          "Begins a turn: every change this agent makes until end_turn is one piece of work, which take_back takes back whole.",
          { { Field { .name = "label", .type = Type::text, .about = "What the turn is for, in a few words", .required = true }, author } }, false, false,
          nullptr },
        { "end_turn", "", "", "End the turn", "Ends this agent's open turn.", { { author } }, false, false, nullptr },
        { "", "POST", "/turn", "Begin or end a turn",
          "Begins a turn with {\"begin\": label}, or ends one with {\"end\": true}. Every change an agent makes in its turn is taken back "
          "together.",
          { { Field { .name = "begin", .type = Type::text, .about = "Begins a turn with this label" },
              Field { .name = "end", .type = Type::flag, .about = "true ends the open turn" }, author } },
          false, false, nullptr },
        { "transport", "POST", "/transport", "Move the transport",
          "Plays, stops, locates, loops, and turns the click and recording on or off, in that order: stop, locate, loop, click, record, "
          "play. In the app, what plays comes out of the person's speakers.",
          { {
              Field { .name = "play", .type = Type::flag, .about = "true starts playing" },
              Field { .name = "stop", .type = Type::flag, .about = "true stops, back to where play started" },
              Field { .name = "locate", .type = Type::whole, .about = "Moves the playhead here, in ticks", .minimum = 0.0 },
              Field { .name = "loop", .type = Type::object, .about = "Sets the loop", .shape = &loopShape() },
              Field { .name = "click", .type = Type::flag, .about = "Turns the click on or off" },
              Field { .name = "record", .type = Type::flag, .about = "Starts or stops recording onto armed tracks; starting also plays" },
              author,
          } },
          false, false, nullptr },
        { "play_notes", "POST", "/notes", "Play notes",
          "Plays notes now on an instrument track, each for its duration. In the app they come out of the person's speakers; "
          "they are not recorded unless the track is armed and recording.",
          { {
              refField("track", Kind::track, "The instrument track that plays them"),
              Field { .name = "notes", .type = Type::list, .about = "The notes, all started at once", .required = true, .shape = &noteShape(),
                      .items = Type::object },
              author,
          } },
          false, false, nullptr },
        { "listen", "POST", "/listen", "Listen",
          "Renders the mix, or one track alone, offline from the latest state, and returns what it sounds like as numbers: peak "
          "and RMS per channel in dBFS, loudness in LUFS, energy in eight bands, and where the sound starts and ends. Plays nothing "
          "aloud. With file, also writes a WAV and gives its path.",
          { {
              refField("track", Kind::track, "One track alone; the whole mix if left out", false),
              Field { .name = "from", .type = Type::whole, .about = "Where to start, in ticks; 0 if left out", .minimum = 0.0 },
              Field { .name = "seconds", .type = Type::number, .about = "How long, up to 30; 4 if left out", .minimum = 0.01, .maximum = 30.0 },
              Field { .name = "file", .type = Type::flag, .about = "true also writes a 32-bit float WAV to the temp folder" },
          } },
          true, false, nullptr },
        { "describe", "GET", "/describe", "Describe the operations",
          "Every operation with its fields and an example, the properties set can change, the instruments, the grid's blocks, the "
          "scales, the error codes, and every request.",
          {}, true, false, nullptr },
        { "", "POST", "/quit", "Quit the silent copy",
          "Quits a silent copy (--silent), which has no window to close. Its project folder goes with it unless it was given one. "
          "The app the person plays refuses it.",
          {}, false, true, nullptr },
    };
}

std::string defaultLabel(const std::vector<Operation>& operations)
{
    const auto first = std::string { operationName(operations.front()) };
    return operations.size() == 1 ? first : first + " and " + std::to_string(operations.size() - 1) + " more";
}

} // namespace

int statusFor(const Error& error)
{
    const auto& code = error.code;
    if (code == "not-found" || code == "unknown-path")
        return 404;
    if (code == "forbidden")
        return 403;
    if (code == "wrong-method")
        return 405;
    if (code == "too-large")
        return 413;
    if (code == "cannot-replay")
        return 410;
    if (code == "busy")
        return 503;
    if (code == "internal")
        return 500;
    if (code == "exists" || code == "in-use" || code == "would-loop" || code == "not-allowed" || code == "changed-since" || code == "turn-open"
        || code == "no-turn" || code == "nothing-to-undo" || code == "nothing-to-redo" || code == "nothing-to-take-back")
        return 409;
    return 400;
}

std::variant<Operation, Error> readOperation(const juce::var& json)
{
    const auto name = json["op"].toString();
    // The reader needs every region and recording to have an id. A new one may leave it out: it gets a stand-in, taken away
    // again so that the core gives it the next free one.
    const char* holder = name == "add-region" ? "region" : name == "add-recording" ? "recording" : nullptr;
    auto copy = json;
    const auto standIn = holder != nullptr && json[holder].isObject() && !json::has(json[holder], "id");
    if (standIn)
    {
        copy = json.clone();
        copy[holder].getDynamicObject()->setProperty("id", juce::String(holder) + ":1");
    }
    auto read = files::operationFromJson(copy);
    if (auto* problem = std::get_if<Error>(&read))
    {
        if (problem->code == "bad-file")
            problem->code = "bad-value";
        return *problem;
    }
    auto operation = std::get<Operation>(std::move(read));
    if (standIn)
    {
        if (auto* region = std::get_if<AddRegion>(&operation))
            region->region.id = 0;
        if (auto* recording = std::get_if<AddRecording>(&operation))
            recording->recording.id = 0;
    }
    return operation;
}

std::variant<Author, Error> authorOf(const juce::var& args)
{
    if (!json::has(args, "author"))
        return Author::agent("port");
    auto name = json::str(args["author"]);
    if (name.starts_with("agent:"))
        name = name.substr(6);
    const auto fits = !name.empty() && name.size() <= 64 && std::all_of(name.begin(), name.end(), [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == ' ' || c == '-' || c == '_' || c == '.';
    });
    if (!fits)
        return Error { "bad-value", "\"author\" names an agent in 1 to 64 letters, digits, spaces, dashes, dots or underscores, such as \"bandmate\"." };
    return Author::agent(std::move(name));
}

Port::Port(Host& host, Dispatcher& dispatcher, Options options)
    : host_(host), dispatcher_(dispatcher), options_(std::move(options)), actions_(makeActions()),
      link_(std::make_shared<std::atomic<Port*>>(this))
{
    // The table above cannot name private members; each action is joined to its function here, by name.
    const std::vector<std::pair<std::string, Reply (Port::*)(const juce::var&)>> runs {
        { "get_state", &Port::getState }, { "apply", &Port::apply },          { "undo", &Port::undo },
        { "redo", &Port::redo },          { "take_back", &Port::takeBack },   { "begin_turn", &Port::beginTurn },
        { "end_turn", &Port::endTurn },   { "/turn", &Port::turn },           { "transport", &Port::transport },
        { "play_notes", &Port::playNotes }, { "listen", &Port::listen },      { "describe", &Port::describe },
        { "/quit", &Port::quit },
    };
    for (auto& action : actions_)
        for (const auto& [name, run] : runs)
            if (name == (action.tool.empty() ? action.path : action.tool))
                action.run = run;

    refresh();
    events_.begin(host_.history().revision());
    host_.history().listen([link = link_](const Change& change) {
        if (auto* port = link->load())
            port->changed(change);
    });
}

Port::~Port()
{
    link_->store(nullptr);
    events_.close();
}

const Action* Port::tool(std::string_view name) const
{
    const auto found = std::find_if(actions_.begin(), actions_.end(), [&](const Action& action) { return !action.tool.empty() && action.tool == name; });
    return found == actions_.end() ? nullptr : &*found;
}

const Action* Port::atPath(std::string_view path) const
{
    const auto found = std::find_if(actions_.begin(), actions_.end(), [&](const Action& action) { return !action.path.empty() && action.path == path; });
    return found == actions_.end() ? nullptr : &*found;
}

std::string Port::version() const
{
    return cygnus::describe(cygnus::version());
}

std::shared_ptr<const Snapshot> Port::snapshot() const
{
    const std::scoped_lock guard { snapshotLock_ };
    return snapshot_;
}

Reply Port::run(const Action& action, const juce::var& arguments)
{
    const auto args = arguments.isVoid() ? juce::var(new juce::DynamicObject()) : arguments;
    std::string author;
    if (const auto who = authorOf(args); std::holds_alternative<Author>(who))
        author = toText(std::get<Author>(who));
    if (auto problem = check(args, action.input))
        return { {}, *problem, author };
    if (action.run == nullptr)
        return refusal("internal", "This request has nothing to run it.", author);
    try
    {
        auto reply = (this->*action.run)(args);
        if (reply.author.empty())
            reply.author = author;
        return reply;
    }
    catch (const std::exception& failure)
    {
        return refusal("internal", std::string { "Something went wrong inside the app: " } + failure.what(), author);
    }
}

Reply Port::onMessageThread(const std::string& author, const std::function<void(Reply&)>& work)
{
    Reply reply;
    reply.author = author;
    reply.error = Error { "busy", "The app did not take the request within " + std::to_string(options_.wait.count())
                                      + " ms, so nothing was changed. Try again." };
    dispatcher_.call(
        [&] {
            reply.error.reset();
            work(reply);
        },
        options_.wait);
    return reply;
}

void Port::refresh()
{
    auto next = std::make_shared<Snapshot>();
    const auto& history = host_.history();
    next->project = std::make_shared<const Project>(history.project());
    next->revision = history.revision();
    for (const auto& recording : next->project->recordings)
        if (auto data = host_.audio(recording.id))
            next->audio[recording.id] = std::move(data);
    for (const auto& turn : history.turns())
        if (turn.open)
            next->openTurns.push_back(turn);
    const std::scoped_lock guard { snapshotLock_ };
    snapshot_ = std::move(next);
}

void Port::changed(const Change& change)
{
    refresh();
    juce::Array<juce::var> operations;
    for (const auto& operation : change.applied)
        operations.add(files::toJson(operation));
    const auto data = Object()
                          .set("what", text(nameOf(change.what)))
                          .set("revision", whole(static_cast<std::int64_t>(change.revision)))
                          .set("author", text(toText(change.author)))
                          .set("label", text(change.label))
                          .set("operations", operations);
    events_.publish({ "change", json::line(data), change.revision });
    if (capturing_)
        captured_ = change;
}

juce::var Port::transportJson(const engine::Readout& readout, const Project& project) const
{
    const auto& time = project.time;
    const auto ticks = static_cast<Ticks>(std::llround(std::max(readout.ticks, 0.0)));
    const auto position = time.meters.position(ticks);
    const auto meter = time.meters.at(position.bar);
    return Object()
        .set("playing", readout.playing)
        .set("recording", readout.recording)
        .set("ticks", whole(ticks))
        .set("bar", whole(position.bar))
        .set("beat", whole(position.beat))
        .set("seconds", thousandths(time.tempos.secondsAt(ticks)))
        .set("tempo", time.tempos.at(ticks))
        .set("meter", text(std::to_string(meter.beats) + "/" + std::to_string(meter.unit)))
        .set("key", text(time.keys.at(ticks).name()))
        .set("click", click_.load())
        .set("sampleRate", readout.sampleRate)
        .set("load", thousandths(static_cast<double>(readout.load)));
}

void Port::poll()
{
    click_.store(host_.clickOn());
    const auto readout = host_.engine().readout();
    const auto snap = snapshot();
    const auto& meters = snap->project->time.meters;
    const auto beat = meters.at(meters.position(static_cast<Ticks>(std::max(readout.ticks, 0.0))).bar).beatLength();
    const auto moved = lastTicks_ < 0.0 || std::abs(readout.ticks - lastTicks_) >= static_cast<double>(beat);
    if (readout.playing == lastPlaying_ && readout.recording == lastRecording_ && !moved)
        return;
    lastPlaying_ = readout.playing;
    lastRecording_ = readout.recording;
    lastTicks_ = readout.ticks;
    events_.publish({ "transport", json::line(transportJson(readout, *snap->project)), 0 });
}

juce::File Port::listenFolder() const
{
    if (options_.listenFolder != juce::File {})
        return options_.listenFolder;
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("CygnusX2").getChildFile("listen");
}

Reply Port::getState(const juce::var&)
{
    const auto snap = snapshot();
    const auto readout = host_.engine().readout();
    const auto& project = *snap->project;

    // What each track plays where the playhead is, while it plays.
    juce::Array<juce::var> now;
    if (readout.playing)
    {
        const auto at = static_cast<Ticks>(readout.ticks);
        for (const auto& track : project.tracks)
            for (const auto& region : track.regions)
                if (region.start <= at && at < project.endOf(track, region))
                    now.add(Object().set("track", text(toText(Ref::track(track.id)))).set("region", text(toText(Ref::region(region.id)))).set("name", text(region.name)));
    }
    juce::Array<juce::var> turns;
    for (const auto& turn : snap->openTurns)
        turns.add(Object().set("turn", whole(static_cast<std::int64_t>(turn.id))).set("author", text(toText(turn.author))).set("label", text(turn.label)));

    return { Object()
                 .set("revision", whole(static_cast<std::int64_t>(snap->revision)))
                 .set("version", text(version()))
                 .set("mode", text(options_.mode))
                 .set("transport", transportJson(readout, project))
                 .set("nowPlaying", now)
                 .set("openTurns", turns)
                 .set("project", files::toJson(project)),
             {}, {} };
}

Reply Port::apply(const juce::var& args)
{
    const auto who = authorOf(args);
    if (const auto* problem = std::get_if<Error>(&who))
        return { {}, *problem, {} };
    const auto author = std::get<Author>(who);
    const auto asker = toText(author);

    std::vector<Operation> operations;
    const auto* list = args["operations"].getArray();
    for (int i = 0; list != nullptr && i < list->size(); ++i)
    {
        auto read = readOperation(list->getReference(i));
        if (auto* problem = std::get_if<Error>(&read))
            return refusal(problem->code, "operations[" + std::to_string(i) + "] (" + json::str(list->getReference(i)["op"]) + "): " + problem->message, asker);
        operations.push_back(std::get<Operation>(std::move(read)));
    }
    if (operations.empty())
        return refusal("empty", "There were no operations to apply.", asker);
    const auto label = json::has(args, "label") ? json::str(args["label"]) : defaultLabel(operations);
    const auto ifRevision = json::has(args, "ifRevision") ? json::asWhole(args["ifRevision"]) : std::nullopt;

    return onMessageThread(asker, [&](Reply& reply) {
        auto& history = host_.history();
        if (ifRevision && static_cast<std::uint64_t>(*ifRevision) != history.revision())
        {
            reply.error = Error { "changed-since", "The project is at revision " + std::to_string(history.revision()) + ", not "
                                                       + std::to_string(*ifRevision) + ". Read it again. Nothing was changed." };
            return;
        }
        captured_.reset();
        capturing_ = true;
        const auto outcome = history.apply(std::move(operations), author, label);
        capturing_ = false;
        if (!outcome.ok)
        {
            reply.error = outcome.error;
            return;
        }
        juce::Array<juce::var> created, applied;
        if (captured_)
            for (const auto& operation : captured_->applied)
            {
                applied.add(files::toJson(operation));
                if (const auto ref = made(operation))
                    created.add(text(toText(*ref)));
            }
        captured_.reset();
        reply.value = Object().set("revision", whole(static_cast<std::int64_t>(outcome.revision))).set("created", created).set("applied", applied);
    });
}

Reply Port::undo(const juce::var& args)
{
    const auto who = authorOf(args);
    return onMessageThread(std::holds_alternative<Author>(who) ? toText(std::get<Author>(who)) : std::string {}, [&](Reply& reply) {
        const auto outcome = host_.history().undo();
        if (!outcome.ok)
            reply.error = outcome.error;
        else
            reply.value = Object().set("revision", whole(static_cast<std::int64_t>(outcome.revision)));
    });
}

Reply Port::redo(const juce::var& args)
{
    const auto who = authorOf(args);
    return onMessageThread(std::holds_alternative<Author>(who) ? toText(std::get<Author>(who)) : std::string {}, [&](Reply& reply) {
        const auto outcome = host_.history().redo();
        if (!outcome.ok)
            reply.error = outcome.error;
        else
            reply.value = Object().set("revision", whole(static_cast<std::int64_t>(outcome.revision)));
    });
}

Reply Port::takeBack(const juce::var& args)
{
    const auto who = authorOf(args);
    if (const auto* problem = std::get_if<Error>(&who))
        return { {}, *problem, {} };
    const auto asking = std::get<Author>(who);
    auto whose = asking;
    if (json::has(args, "whose"))
    {
        const auto written = json::str(args["whose"]);
        whose = authorFromText(written).value_or(Author::agent(written));
    }
    return onMessageThread(toText(asking), [&](Reply& reply) {
        const auto outcome = host_.history().takeBack(whose, asking);
        if (!outcome.ok)
            reply.error = outcome.error;
        else
            reply.value = Object().set("revision", whole(static_cast<std::int64_t>(outcome.revision))).set("whose", text(toText(whose)));
    });
}

Reply Port::beginTurn(const juce::var& args)
{
    const auto who = authorOf(args);
    if (const auto* problem = std::get_if<Error>(&who))
        return { {}, *problem, {} };
    const auto author = std::get<Author>(who);
    const auto label = json::str(args["label"]);
    return onMessageThread(toText(author), [&](Reply& reply) {
        auto& history = host_.history();
        const auto outcome = history.beginTurn(author, label);
        if (!outcome.ok)
        {
            reply.error = outcome.error;
            return;
        }
        refresh();
        reply.value = Object().set("turn", whole(static_cast<std::int64_t>(history.turns().back().id))).set("revision", whole(static_cast<std::int64_t>(outcome.revision)));
    });
}

Reply Port::endTurn(const juce::var& args)
{
    const auto who = authorOf(args);
    if (const auto* problem = std::get_if<Error>(&who))
        return { {}, *problem, {} };
    const auto author = std::get<Author>(who);
    return onMessageThread(toText(author), [&](Reply& reply) {
        const auto outcome = host_.history().endTurn(author);
        if (!outcome.ok)
        {
            reply.error = outcome.error;
            return;
        }
        refresh();
        reply.value = Object().set("revision", whole(static_cast<std::int64_t>(outcome.revision)));
    });
}

Reply Port::turn(const juce::var& args)
{
    const auto begins = json::has(args, "begin");
    const auto ends = json::has(args, "end");
    if (begins == ends)
        return refusal("bad-value", "Send {\"begin\": label} to begin a turn, or {\"end\": true} to end one.");
    auto forwarded = Object();
    if (json::has(args, "author"))
        forwarded.set("author", args["author"]);
    if (begins)
        return beginTurn(forwarded.set("label", args["begin"]));
    if (!static_cast<bool>(args["end"]))
        return refusal("bad-value", "\"end\" takes true.");
    return endTurn(forwarded);
}

Reply Port::transport(const juce::var& args)
{
    const auto who = authorOf(args);
    const auto asker = std::holds_alternative<Author>(who) ? toText(std::get<Author>(who)) : std::string {};
    for (const auto* only : { "play", "stop" })
        if (json::has(args, only) && !static_cast<bool>(args[only]))
            return refusal("bad-value", std::string { "\"" } + only + "\" takes true.", asker);
    const auto play = json::has(args, "play");
    const auto stop = json::has(args, "stop");
    if (play && stop)
        return refusal("bad-value", "Play or stop, not both.", asker);
    std::optional<Ticks> locate;
    if (json::has(args, "locate"))
        locate = *json::asWhole(args["locate"]);
    struct Loop
    {
        Ticks from = 0, to = 0;
        bool on = true;
    };
    std::optional<Loop> loop;
    if (json::has(args, "loop"))
    {
        const auto& given = args["loop"];
        loop = Loop { *json::asWhole(given["from"]), *json::asWhole(given["to"]), !json::has(given, "on") || static_cast<bool>(given["on"]) };
        if (loop->to <= loop->from)
            return refusal("out-of-range", "A loop ends after it starts.", asker);
    }
    const std::optional<bool> click = json::has(args, "click") ? std::optional { static_cast<bool>(args["click"]) } : std::nullopt;
    const std::optional<bool> record = json::has(args, "record") ? std::optional { static_cast<bool>(args["record"]) } : std::nullopt;
    if (!play && !stop && !locate && !loop && !click && !record)
        return refusal("empty", "Say what the transport should do: play, stop, locate, loop, click or record.", asker);

    return onMessageThread(asker, [&](Reply& reply) {
        auto& engine = host_.engine();
        juce::Array<juce::var> done;
        if (stop)
        {
            engine.stop();
            done.add("stop");
        }
        if (locate)
        {
            engine.locate(*locate);
            done.add("locate");
        }
        if (loop)
        {
            engine.setLoop(loop->from, loop->to, loop->on);
            done.add("loop");
        }
        if (click)
        {
            host_.setClick(*click);
            click_.store(*click);
            done.add("click");
        }
        if (record)
        {
            host_.setRecording(*record);
            done.add("record");
        }
        if (play)
        {
            engine.play();
            done.add("play");
        }
        reply.value = Object().set("done", done);
    });
}

Reply Port::playNotes(const juce::var& args)
{
    const auto who = authorOf(args);
    const auto asker = std::holds_alternative<Author>(who) ? toText(std::get<Author>(who)) : std::string {};
    const auto track = idOf(args["track"], Kind::track);
    if (!track)
        return refusal("bad-value", "\"track\" should name a track, such as \"track:1\".", asker);
    struct Played
    {
        int number = 60;
        float velocity = 0.8f;
        int milliseconds = 500;
    };
    std::vector<Played> notes;
    const auto& list = *args["notes"].getArray();
    if (list.isEmpty() || list.size() > 64)
        return refusal("out-of-range", "Play 1 to 64 notes at once.", asker);
    for (const auto& note : list)
    {
        Played played;
        played.number = *noteNumber(note["number"]);
        if (json::has(note, "velocity"))
        {
            const auto velocity = static_cast<double>(note["velocity"]);
            if (velocity <= 0.0)
                return refusal("out-of-range", "A note's velocity is above 0, up to 1.", asker);
            played.velocity = static_cast<float>(velocity);
        }
        if (json::has(note, "duration"))
            played.milliseconds = static_cast<int>(std::lround(static_cast<double>(note["duration"])));
        notes.push_back(played);
    }

    return onMessageThread(asker, [&](Reply& reply) {
        const auto* found = host_.history().project().track(*track);
        if (found == nullptr)
        {
            reply.error = Error { "not-found", toText(Ref::track(*track)) + " is not in the project." };
            return;
        }
        if (found->kind != TrackKind::instrument || found->instrument.empty())
        {
            reply.error = Error { "not-allowed", toText(Ref::track(*track)) + " has no instrument to play notes." };
            return;
        }
        auto& engine = host_.engine();
        juce::Array<juce::var> numbers;
        for (const auto& note : notes)
        {
            engine.note(*track, note.number, note.velocity, true);
            dispatcher_.later(std::chrono::milliseconds { note.milliseconds },
                              [host = &host_, id = *track, number = note.number] { host->engine().note(id, number, 0.0f, false); });
            numbers.add(note.number);
        }
        reply.value = Object().set("track", text(toText(Ref::track(*track)))).set("notes", numbers).set("ticks", whole(static_cast<std::int64_t>(engine.readout().ticks)));
    });
}

Reply Port::listen(const juce::var& args)
{
    if (listening_.fetch_add(1) >= maxListening)
    {
        listening_.fetch_sub(1);
        return refusal("busy", "The port is already listening " + std::to_string(maxListening) + " times at once. Try again when one is done.");
    }
    struct Done
    {
        std::atomic<int>& count;
        ~Done() { count.fetch_sub(1); }
    } done { listening_ };

    const auto snap = snapshot();
    const auto& project = *snap->project;
    const auto from = json::has(args, "from") ? static_cast<Ticks>(*json::asWhole(args["from"])) : Ticks { 0 };
    const auto seconds = json::has(args, "seconds") ? static_cast<double>(args["seconds"]) : 4.0;
    std::optional<std::uint64_t> track;
    if (json::has(args, "track"))
    {
        track = idOf(args["track"], Kind::track);
        if (!track || project.track(*track) == nullptr)
            return refusal("not-found", json::str(args["track"]) + " is not in the project.");
    }

    const AudioLookup lookup = [&snap](std::uint64_t recording) -> std::shared_ptr<const AudioData> {
        const auto found = snap->audio.find(recording);
        return found == snap->audio.end() ? nullptr : found->second;
    };
    const auto audio = track ? engine::renderTrack(project, lookup, *track, from, seconds, listenRate)
                             : engine::renderMix(project, lookup, from, seconds, listenRate);
    const auto hearing = hear(audio);

    juce::Array<juce::var> peaks, levels, bandList;
    for (const auto peak : hearing.peakDb)
        peaks.add(tenths(peak));
    for (const auto level : hearing.rmsDb)
        levels.add(tenths(level));
    for (const auto& band : hearing.bands)
        bandList.add(Object().set("name", text(band.name)).set("fromHz", band.fromHz).set("toHz", band.toHz).set("db", tenths(band.db)).set("percent", tenths(band.percent)));
    const auto& tempos = project.time.tempos;
    const auto at = [&](std::optional<double> offset) -> juce::var {
        if (!offset)
            return {};
        return Object().set("seconds", thousandths(*offset)).set("ticks", whole(tempos.ticksAt(tempos.secondsAt(from) + *offset)));
    };
    Object out;
    out.set("what", text(track ? toText(Ref::track(*track)) : std::string { "mix" }))
        .set("revision", whole(static_cast<std::int64_t>(snap->revision)))
        .set("from", whole(from))
        .set("seconds", hearing.seconds)
        .set("sampleRate", listenRate)
        .set("silent", hearing.silent)
        .set("peakDb", peaks)
        .set("rmsDb", levels)
        .set("loudnessLufs", hearing.loudness ? juce::var(tenths(*hearing.loudness)) : juce::var())
        .set("bands", bandList)
        .set("start", at(hearing.start))
        .set("end", at(hearing.end));

    if (json::has(args, "file") && static_cast<bool>(args["file"]))
    {
        const auto folder = listenFolder();
        folder.createDirectory();
        const auto name = "listen " + juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S") + " r" + juce::String(static_cast<juce::int64>(snap->revision));
        const auto file = folder.getChildFile(juce::String(files::freeFileName(folder, name.toStdString())));
        if (const auto problem = files::writeAudio(file, audio))
            return refusal("internal", "The sound could not be written to " + file.getFullPathName().toStdString() + ": " + problem->message);
        // The disk is small: only the newest files stay.
        auto written = folder.findChildFiles(juce::File::findFiles, false, "*.wav");
        std::sort(written.begin(), written.end(), [](const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
        for (int i = static_cast<int>(keptFiles); i < written.size(); ++i)
            written.getReference(i).deleteFile();
        out.set("file", file.getFullPathName());
    }
    return { out, {}, {} };
}

Reply Port::quit(const juce::var&)
{
    if (options_.mode != "silent")
        return { {}, Error { "not-allowed", "Only a silent copy quits when asked. The app is the person's to close." }, {} };
    return onMessageThread({}, [&](Reply& reply) {
        host_.quit();
        reply.value = json::Object().set("quitting", true);
    });
}

Reply Port::describe(const juce::var&)
{
    auto out = describeOperations();
    juce::Array<juce::var> requests;
    for (const auto& action : actions_)
    {
        Object request;
        if (!action.tool.empty())
            request.set("tool", text(action.tool));
        if (!action.path.empty())
            request.set("http", text(action.method + " " + action.path));
        request.set("about", text(action.about)).set("fields", describeShape(action.input));
        requests.add(request);
    }
    auto* object = out.getDynamicObject();
    object->setProperty("version", text(version()));
    object->setProperty("mode", text(options_.mode));
    object->setProperty("requests", requests);
    return { out, {}, {} };
}

} // namespace cygnus::agent
