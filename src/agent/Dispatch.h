#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace cygnus::agent {

// Carries work to the message thread, the only thread that may change the project or send the engine commands.
class Dispatcher
{
public:
    virtual ~Dispatcher() = default;

    // Runs `work` on the message thread and waits for it, up to `limit`. False if it had not started by then, and then it
    // never runs: so "busy" means nothing was changed.
    virtual bool call(std::function<void()> work, std::chrono::milliseconds limit) = 0;

    // Runs `work` on the message thread after `delay`, without waiting for it.
    virtual void later(std::chrono::milliseconds delay, std::function<void()> work) = 0;
};

// The app's: JUCE's message thread.
class MessageThreadDispatcher final : public Dispatcher
{
public:
    MessageThreadDispatcher();
    ~MessageThreadDispatcher() override;

    bool call(std::function<void()> work, std::chrono::milliseconds limit) override;
    void later(std::chrono::milliseconds delay, std::function<void()> work) override;

    // From the message thread, before what the work reaches goes: waiting calls give up, and work not yet started never runs.
    void stop();

private:
    std::shared_ptr<std::atomic<bool>> open_;
};

// For tests: the caller's thread stands for the message thread. Work for later waits until runLater().
class InlineDispatcher final : public Dispatcher
{
public:
    bool call(std::function<void()> work, std::chrono::milliseconds limit) override;
    void later(std::chrono::milliseconds delay, std::function<void()> work) override;

    // Runs what was put off, and says how many.
    int runLater();
    bool refuse = false; // stands for a message thread that is held up: every call is busy

private:
    std::mutex lock_;
    std::vector<std::function<void()>> later_;
};

} // namespace cygnus::agent
