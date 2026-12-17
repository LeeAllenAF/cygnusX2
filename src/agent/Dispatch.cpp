#include "agent/Dispatch.h"

#include <juce_events/juce_events.h>

namespace cygnus::agent {

namespace {

// One call's progress, shared by the thread that waits and the message thread that runs it.
struct Call
{
    enum : int
    {
        waiting,
        started,
        abandoned,
    };
    std::atomic<int> phase { waiting };
    juce::WaitableEvent done;
};

} // namespace

MessageThreadDispatcher::MessageThreadDispatcher() : open_(std::make_shared<std::atomic<bool>>(true)) {}

MessageThreadDispatcher::~MessageThreadDispatcher()
{
    stop();
}

void MessageThreadDispatcher::stop()
{
    open_->store(false);
}

bool MessageThreadDispatcher::call(std::function<void()> work, std::chrono::milliseconds limit)
{
    if (!open_->load())
        return false;
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        work();
        return true;
    }

    auto call = std::make_shared<Call>();
    const auto posted = juce::MessageManager::callAsync([call, open = open_, &work] {
        auto expected = static_cast<int>(Call::waiting);
        if (!call->phase.compare_exchange_strong(expected, Call::started))
            return; // the caller gave up, and `work` is gone with it
        if (open->load())
            work();
        call->done.signal();
    });
    if (!posted)
        return false;

    // Waits in short slices, so stopping the app does not wait out the limit.
    const auto until = std::chrono::steady_clock::now() + limit;
    while (std::chrono::steady_clock::now() < until && open_->load())
        if (call->done.wait(20.0))
            return true;

    auto expected = static_cast<int>(Call::waiting);
    if (call->phase.compare_exchange_strong(expected, Call::abandoned))
        return false;
    call->done.wait(-1.0); // it has started: it finishes soon, and the caller must not go on before it does
    return true;
}

void MessageThreadDispatcher::later(std::chrono::milliseconds delay, std::function<void()> work)
{
    juce::Timer::callAfterDelay(static_cast<int>(delay.count()), [open = open_, work = std::move(work)] {
        if (open->load())
            work();
    });
}

bool InlineDispatcher::call(std::function<void()> work, std::chrono::milliseconds)
{
    if (refuse)
        return false;
    work();
    return true;
}

void InlineDispatcher::later(std::chrono::milliseconds, std::function<void()> work)
{
    const std::scoped_lock guard { lock_ };
    later_.push_back(std::move(work));
}

int InlineDispatcher::runLater()
{
    std::vector<std::function<void()>> due;
    {
        const std::scoped_lock guard { lock_ };
        due.swap(later_);
    }
    for (auto& work : due)
        work();
    return static_cast<int>(due.size());
}

} // namespace cygnus::agent
