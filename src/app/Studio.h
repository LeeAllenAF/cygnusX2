#pragma once

#include "core/History.h"
#include "engine/Engine.h"
#include "io/AudioHost.h"

#include <juce_events/juce_events.h>

#include <memory>

namespace cygnus {

// What the app plays: the project, its history, the engine, and the audio devices. One a run.
class Studio final : private juce::Timer
{
public:
    // Without devices for the smoke test, which must open neither an audio interface nor a MIDI port.
    explicit Studio(bool withDevices);
    ~Studio() override;

    engine::Engine& engine() { return engine_; }
    io::AudioHost* host() { return host_.get(); }
    const Project& project() const { return project_; }
    History& history() { return history_; }

    // The demo tracks, until the window can make tracks: a synth that MIDI input and the letter keys play, and a kit on the
    // number keys.
    static constexpr std::uint64_t synthTrack = 1;
    static constexpr std::uint64_t kitTrack = 2;

    void playOrStop();
    void backToStart();
    void toggleClick();
    bool clickOn() const { return click_; }

    // Why the audio device did not open, or nothing.
    const juce::String& deviceProblem() const { return problem_; }

private:
    void timerCallback() override;

    Project project_;
    History history_ { project_ };
    engine::Engine engine_;
    std::unique_ptr<io::AudioHost> host_;
    juce::String problem_;
    bool click_ = false;
    int sinceMetrics_ = 0;
};

} // namespace cygnus
