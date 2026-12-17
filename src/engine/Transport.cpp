#include "engine/Transport.h"

#include <algorithm>
#include <cmath>

namespace cygnus::engine {

void Transport::play()
{
    if (playing_)
        return;
    playing_ = true;
    started_ = position_;
}

void Transport::stop()
{
    if (!playing_)
        return;
    playing_ = false;
    if (returnOnStop_)
        position_ = started_;
}

void Transport::locate(double ticks)
{
    position_ = std::max(0.0, ticks);
}

void Transport::setLoop(double from, double to, bool on)
{
    if (on && (from < 0.0 || to - from < shortestLoop))
        return;
    loopFrom_ = from;
    loopTo_ = to;
    looping_ = on;
}

std::size_t Transport::advance(int samples, const TempoMap& tempos, std::span<Stretch> out)
{
    if (!playing_ || samples <= 0)
        return 0;

    std::size_t written = 0;
    int done = 0;
    while (done < samples)
    {
        const auto perSample = tempos.at(static_cast<Ticks>(position_)) / 60.0 * static_cast<double>(ticksPerQuarter) / sampleRate_;
        auto length = samples - done;
        auto end = position_ + length * perSample;
        const auto wraps = looping_ && position_ < loopTo_ && end >= loopTo_;
        if (wraps)
        {
            length = std::clamp(static_cast<int>(std::ceil((loopTo_ - position_) / perSample)), 1, length);
            end = loopTo_;
        }
        if (written < out.size())
            out[written++] = { done, length, position_, end };
        // The part of a sample beyond the loop's end carries over to its start.
        position_ = wraps ? loopFrom_ + std::max(0.0, position_ + length * perSample - loopTo_) : end;
        done += length;
    }
    return written;
}

} // namespace cygnus::engine
