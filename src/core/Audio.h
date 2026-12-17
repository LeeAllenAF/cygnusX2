#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace cygnus {

// A recording's samples in memory, as the engine plays them. Read from a file by src/files; never changed once made, so
// the engine may share it across threads.
struct AudioData
{
    double sampleRate = 48000.0;
    std::vector<std::vector<float>> channels;

    std::int64_t frames() const { return channels.empty() ? 0 : static_cast<std::int64_t>(channels.front().size()); }
};

// Finds a recording's samples by its id, or nothing if they are not loaded.
using AudioLookup = std::function<std::shared_ptr<const AudioData>(std::uint64_t recording)>;

} // namespace cygnus
