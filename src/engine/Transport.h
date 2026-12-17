#pragma once

#include "core/Time.h"

#include <cstddef>
#include <span>

namespace cygnus::engine {

// A stretch of a block in which the music moves steadily: `samples` samples from `offset`, ticks `from` to `to`.
struct Stretch
{
    int offset = 0;
    int samples = 0;
    double from = 0.0;
    double to = 0.0;
};

// Where the music is. It lives on the audio thread; the engine passes it what the message thread asks for. The playhead,
// where play started, and the loop are kept apart, and no gesture sets two of them (core proposal, "Time").
class Transport
{
public:
    static constexpr double shortestLoop = ticksPerQuarter / 4.0; // a 16th note, so a block wraps a few times at most

    void setSampleRate(double sampleRate) { sampleRate_ = sampleRate; }

    bool playing() const { return playing_; }
    double position() const { return position_; }
    bool looping() const { return looping_; }

    void play();                                 // from the playhead, which is remembered as where play started
    void stop();                                 // and back to where play started, if returning on stop
    void locate(double ticks);                   // the playhead only
    void setLoop(double from, double to, bool on); // a loop shorter than shortestLoop is not taken
    void setReturnOnStop(bool on) { returnOnStop_ = on; }

    // Moves on by `samples` samples, splitting them into stretches at the loop's end. Returns how many it wrote. The tempo
    // is taken where each stretch starts; a change inside a block waits for the next.
    std::size_t advance(int samples, const TempoMap& tempos, std::span<Stretch> out);

private:
    double sampleRate_ = 48000.0;
    double position_ = 0.0, started_ = 0.0, loopFrom_ = 0.0, loopTo_ = 0.0;
    bool playing_ = false, looping_ = false, returnOnStop_ = true;
};

} // namespace cygnus::engine
