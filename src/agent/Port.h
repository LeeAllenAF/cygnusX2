#pragma once

#include "agent/Dispatch.h"
#include "agent/Events.h"
#include "agent/Schema.h"
#include "core/Audio.h"
#include "core/History.h"
#include "engine/Engine.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// The agent port: one interface to the workstation for agents, made of operations, reads, events and listening. MCP
// (Mcp.h) and plain HTTP (Http.h) are two ways in to the same actions, described once (Schema.h).
namespace cygnus::agent {

// The app as the port reaches it. The app gives one, tests give their own. Everything here is called on the message
// thread, except engine().readout(), which any thread may read.
class Host
{
public:
    virtual ~Host() = default;
    virtual History& history() = 0;
    virtual engine::Engine& engine() = 0;
    virtual std::shared_ptr<const AudioData> audio(std::uint64_t recording) = 0; // a recording's samples, if loaded
    virtual bool clickOn() const = 0;
    virtual void setClick(bool on) = 0;
    virtual void setRecording(bool on) = 0;
    // Quits the app. Only a silent copy is ever asked: a windowless app cannot be closed the usual way.
    virtual void quit() {}
};

// What reads see: the project as it was after its latest change, so a read never waits for the message thread.
struct Snapshot
{
    std::shared_ptr<const Project> project;
    std::uint64_t revision = 0;
    std::map<std::uint64_t, std::shared_ptr<const AudioData>> audio; // samples never change once made, so they are shared
    std::vector<Turn> openTurns;
};

// The answer to one request: a value, or why not.
struct Reply
{
    juce::var value;
    std::optional<Error> error;
    std::string author; // who asked, for the log
};

// The HTTP status that goes with an error code.
int statusFor(const Error& error);

class Port;

// One thing the port can be asked, as an MCP tool, an HTTP request, or both.
struct Action
{
    std::string tool;   // the MCP tool; empty for HTTP only
    std::string method; // "GET" or "POST"; empty for MCP only
    std::string path;
    std::string title;
    std::string about;
    Shape input;
    bool readOnly = false;
    bool destructive = false; // may take away what someone made
    Reply (Port::*run)(const juce::var&) = nullptr;
};

struct Options
{
    std::string mode = "app"; // "app", or "silent" for a copy with no devices
    juce::File listenFolder;  // where listen writes files; empty for CygnusX2/listen in the system's temp folder
    std::chrono::milliseconds wait { 2000 }; // how long a change waits for the message thread before it is "busy"
};

class Port
{
public:
    static constexpr double maxListenSeconds = 30.0;
    static constexpr int maxListening = 2; // renders at once, so listening cannot take every processor
    static constexpr std::size_t keptFiles = 20;

    // On the message thread: takes the first snapshot and listens to the history.
    Port(Host& host, Dispatcher& dispatcher, Options options = {});
    ~Port();
    Port(const Port&) = delete;
    Port& operator=(const Port&) = delete;

    const std::vector<Action>& actions() const { return actions_; }
    const Action* tool(std::string_view name) const;
    const Action* atPath(std::string_view path) const;

    // Checks the arguments against the action's shape, then runs it. From any thread but the message thread.
    Reply run(const Action& action, const juce::var& arguments);

    std::shared_ptr<const Snapshot> snapshot() const;
    Events& events() { return events_; }
    const Options& options() const { return options_; }
    std::string version() const;

    // On the message thread, ten times a second: a transport event when it starts, stops, records or moves by a beat.
    void poll();

private:
    Reply getState(const juce::var& args);
    Reply apply(const juce::var& args);
    Reply undo(const juce::var& args);
    Reply redo(const juce::var& args);
    Reply takeBack(const juce::var& args);
    Reply beginTurn(const juce::var& args);
    Reply endTurn(const juce::var& args);
    Reply turn(const juce::var& args);
    Reply transport(const juce::var& args);
    Reply playNotes(const juce::var& args);
    Reply listen(const juce::var& args);
    Reply describe(const juce::var& args);
    Reply quit(const juce::var& args);

    // Runs work on the message thread; the reply says "busy" if it could not start in time.
    Reply onMessageThread(const std::string& author, const std::function<void(Reply&)>& work);
    void refresh();
    void changed(const Change& change);
    juce::var transportJson(const engine::Readout& readout, const Project& project) const;
    juce::File listenFolder() const;

    Host& host_;
    Dispatcher& dispatcher_;
    Options options_;
    std::vector<Action> actions_;
    Events events_;

    mutable std::mutex snapshotLock_;
    std::shared_ptr<const Snapshot> snapshot_;

    // The message thread's.
    std::shared_ptr<std::atomic<Port*>> link_; // the history's listener reaches the port through it, and finds nothing once it is gone
    std::optional<Change> captured_;           // the change an apply made, caught by the listener
    bool capturing_ = false;
    bool lastPlaying_ = false, lastRecording_ = false;
    double lastTicks_ = -1.0;

    std::atomic<bool> click_ { false };
    std::atomic<int> listening_ { 0 };
};

// Reads one operation as agents write it, through the project's reader (files::operationFromJson). A new region or
// recording may leave out its id, and gets the next free one.
std::variant<Operation, Error> readOperation(const juce::var& json);

// Which agent a request names, from its "author": "bandmate" becomes agent:bandmate, and none agent:port.
std::variant<Author, Error> authorOf(const juce::var& args);

} // namespace cygnus::agent
