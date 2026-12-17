#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace cygnus::engine {

// The samples of some channels. Made off the audio thread, at the largest block it will hold; on the audio thread it is
// only read and written, never resized.
class Buffer
{
public:
    Buffer() = default;

    Buffer(int channels, int samples)
        : samples_(samples), storage_(static_cast<std::size_t>(channels) * static_cast<std::size_t>(samples)), pointers_(static_cast<std::size_t>(channels))
    {
        for (std::size_t c = 0; c < pointers_.size(); ++c)
            pointers_[c] = storage_.data() + c * static_cast<std::size_t>(samples);
    }

    // Moving keeps the samples where they are, so pointers into them stay good; copying would not.
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer&&) noexcept = default;
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    int channels() const { return static_cast<int>(pointers_.size()); }
    int samples() const { return samples_; }
    float* channel(int index) { return pointers_[static_cast<std::size_t>(index)]; }
    const float* channel(int index) const { return pointers_[static_cast<std::size_t>(index)]; }
    float* const* data() { return pointers_.data(); }

    void clear(int count)
    {
        for (auto* channel : pointers_)
            std::fill_n(channel, count, 0.0f);
    }

private:
    int samples_ = 0;
    std::vector<float> storage_;
    std::vector<float*> pointers_;
};

} // namespace cygnus::engine
