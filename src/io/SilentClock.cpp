#include "io/SilentClock.h"

#include <chrono>

namespace cygnus::io {

SilentClock::SilentClock(engine::Engine& engine) : engine_(engine), left_(block), right_(block)
{
    engine_.prepare(sampleRate, block);
    thread_ = std::thread([this] { run(); });
}

SilentClock::~SilentClock()
{
    running_.store(false);
    if (thread_.joinable())
        thread_.join();
}

void SilentClock::run()
{
    using Clock = std::chrono::steady_clock;
    const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(block / sampleRate));
    auto next = Clock::now();
    float* outputs[2] = { left_.data(), right_.data() };
    while (running_.load())
    {
        engine_.process(nullptr, 0, outputs, 2, block);
        next += period;
        // After a stall, such as the computer sleeping, it carries on from now rather than racing to catch up.
        if (Clock::now() - next > std::chrono::milliseconds { 200 })
            next = Clock::now();
        std::this_thread::sleep_until(next);
    }
}

} // namespace cygnus::io
