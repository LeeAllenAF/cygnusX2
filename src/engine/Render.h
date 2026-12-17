#pragma once

#include "core/Audio.h"
#include "core/Project.h"

// Rendering a project offline, faster than real time, beside renderTrack in Engine.h: what an agent hears when it listens.
namespace cygnus::engine {

// Renders the whole mix, as the master plays it, from `from` for `seconds`: every track through its grid, fader and busses,
// with nothing armed and no click. The result is stereo at `sampleRate`. Safe on any thread: it makes an offline engine of
// its own and shares nothing with the one that plays.
AudioData renderMix(const Project& project, const AudioLookup& audio, Ticks from, double seconds, double sampleRate);

} // namespace cygnus::engine
