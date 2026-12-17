#pragma once

#include "engine/Engine.h"

#include <atomic>
#include <thread>
#include <vector>

namespace cygnus::io {

// Stands in for an audio device in a copy with none (--silent, and the smoke test): it calls the engine in real time from a
// thread of its own and throws the sound away, so the transport moves and notes play as they would aloud. It opens nothing.
class SilentClock
{
public:
    static constexpr double sampleRate = 48000.0;
    static constexpr int block = 512;

    // Prepares the engine, from the message thread, and starts.
    explicit SilentClock(engine::Engine& engine);
    // Stops before the engine goes.
    ~SilentClock();

    SilentClock(const SilentClock&) = delete;
    SilentClock& operator=(const SilentClock&) = delete;

private:
    void run();

    engine::Engine& engine_;
    std::vector<float> left_, right_;
    std::atomic<bool> running_ { true };
    std::thread thread_;
};

} // namespace cygnus::io
