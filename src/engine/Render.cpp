#include "engine/Render.h"

#include "engine/Engine.h"

#include <algorithm>
#include <cmath>

namespace cygnus::engine {

AudioData renderMix(const Project& project, const AudioLookup& audio, Ticks from, double seconds, double sampleRate)
{
    // As it plays, but nothing records or listens to the interface's inputs: there are none here.
    auto quiet = project;
    for (auto& track : quiet.tracks)
        track.armed = false;

    constexpr int block = 512;
    Engine engine { true };
    engine.prepare(sampleRate, block);
    engine.update(quiet, audio);
    engine.locate(std::max<Ticks>(from, 0));
    engine.play();

    AudioData out;
    out.sampleRate = sampleRate;
    const auto total = static_cast<std::size_t>(std::ceil(std::max(seconds, 0.0) * sampleRate));
    out.channels.assign(2, std::vector<float>(total));
    for (std::size_t at = 0; at < total; at += block)
    {
        float* channels[2] = { out.channels[0].data() + at, out.channels[1].data() + at };
        engine.process(nullptr, 0, channels, 2, static_cast<int>(std::min<std::size_t>(block, total - at)));
        engine.tidy();
    }
    return out;
}

} // namespace cygnus::engine
