#pragma once

#include "agent/Http.h"
#include "agent/Json.h"
#include "agent/Port.h"
#include "core/History.h"
#include "core/Log.h"
#include "engine/Engine.h"

#include <map>
#include <memory>
#include <string>

// What the agent port's tests share: a project to work on and a port in front of it, with no socket, no message loop and
// no device. The test's own thread stands for the message thread.
namespace cygnus::testing {

// Collects the log while a test runs, and lets go of it afterwards.
struct LogWatch
{
    std::shared_ptr<log::MemorySink> sink = std::make_shared<log::MemorySink>();
    LogWatch() { log::use(sink); }
    ~LogWatch() { log::use(nullptr); }
};

// The project the schema's examples suit: track:1 plays test-synth with region:2 and sends to bus:4; track:3 is audio with
// region:7 playing recording:6; group:5; recording:8 is unused; a meter change at bar 4, a tempo change at 7680 and a key
// change at 3840.
inline Project exampleProject()
{
    Project project;
    History history { project };
    Region figure;
    figure.id = 2;
    figure.name = "Figure";
    figure.length = 3840;
    figure.notes = { { 0, 480, 60, 0.8 }, { 960, 480, 64, 0.8 }, { 1920, 480, 67, 0.8 } };
    Region take;
    take.id = 7;
    take.recording = 6;
    take.frames = 48000;
    const auto dorian = scaleCalled("dorian").value_or(0);
    Clip verse;
    verse.id = 11;
    verse.scene = 10;
    verse.content.name = "Verse";
    verse.content.length = 1920;
    verse.content.notes = { { 0, 960, 62, 0.8 }, { 960, 960, 65, 0.8 } };
    const auto outcome = history.apply({ AddTrack { 1, TrackKind::instrument, -1, "Synth", "test-synth" }, AddRegion { 1, figure, -1 },
                                         AddTrack { 3, TrackKind::audio, -1, "Audio", {} }, AddBus { 4, -1, "Reverb" }, AddGroup { 5, "Drums", 0 },
                                         AddRecording { { 6, "Take", "take.wav", 2, 48000.0, 48000 } }, AddRegion { 3, take, -1 },
                                         AddRecording { { 8, "Spare", "spare.wav", 1, 48000.0, 1000 } }, SetSend { Ref::track(1), 4, -10.0, false },
                                         SetMeter { 4, { 3, 4 } }, SetTempo { 7680, 140.0 }, SetKey { 3840, { 2, dorian } },
                                         AddBlock { Ref::bus(4), { 9, "delay", {} } }, Connect { Ref::bus(4), { { 0, 0 }, { 9, 0 } } },
                                         Connect { Ref::bus(4), { { 9, 0 }, { 0, 0 } } }, AddScene { { 10, "Verse" }, -1 }, PutClip { 1, verse } },
                                       Author { Author::Who::system, {} }, "Example project");
    if (!outcome.ok)
        throw std::runtime_error("The example project could not be made: " + outcome.error.message);
    return project;
}

// The app as the port reaches it, standing in for the studio.
struct Rig final : agent::Host
{
    Project project = exampleProject();
    History changes { project };
    engine::Engine player { true };
    std::map<std::uint64_t, std::shared_ptr<const AudioData>> samples;
    bool click = false, recording = false;

    History& history() override { return changes; }
    engine::Engine& engine() override { return player; }
    std::shared_ptr<const AudioData> audio(std::uint64_t id) override
    {
        const auto found = samples.find(id);
        return found == samples.end() ? nullptr : found->second;
    }
    bool clickOn() const override { return click; }
    void setClick(bool on) override { click = on; }
    void setRecording(bool on) override { recording = on; }
    void quit() override { quitAsked = true; }
    bool quitAsked = false;
};

// A port and its router over a rig, as the app has them.
struct PortRig
{
    Rig rig;
    agent::InlineDispatcher dispatcher;
    agent::Port port;
    agent::Router router { port };

    explicit PortRig(agent::Options options = {}) : port(rig, dispatcher, std::move(options)) {}

    agent::Response send(const std::string& method, const std::string& target, const std::string& body = {},
                         std::map<std::string, std::string> headers = {})
    {
        std::string head = method + " " + target + " HTTP/1.1\r\n";
        if (!headers.contains("host"))
            headers["host"] = "127.0.0.1:5865";
        for (const auto& [name, value] : headers)
            head += name + ": " + value + "\r\n";
        agent::Request request;
        if (agent::readHead(head, request))
            throw std::runtime_error("bad request head");
        request.body = body;
        return router.handle(request);
    }

    // The body of a response, read as JSON.
    static juce::var json(const agent::Response& response)
    {
        std::string problem;
        return agent::json::parse(response.body, problem).value_or(juce::var());
    }
};

inline std::string code(const agent::Response& response)
{
    return PortRig::json(response)["error"]["code"].toString().toStdString();
}

} // namespace cygnus::testing
