#pragma once

#include "core/Catalog.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace cygnus::engine {

// One output of an instrument: a mono or stereo signal. A track's grid gets a point for each.
struct Output
{
    std::string name;
    int channels = 2;
};

// A note to play, at a sample within the block being rendered.
struct Note
{
    int offset = 0;
    std::uint8_t number = 60;
    float velocity = 0.8f;
    bool on = true;
};

// Turns notes into sound, through outputs it declares: a synth one stereo pair, a drum kit as many as it is set to. Not
// built on the grid; it feeds the grid (decided 2026-12-17). Its settings and outputs are as the catalog (core/Catalog.h)
// describes them. prepare() is called on the message thread before it plays, and set() on the message thread at any time:
// settings are atomics. render() and silence() run on the audio thread, and never allocate, lock or wait.
class Instrument
{
public:
    virtual ~Instrument() = default;

    virtual std::string_view id() const = 0;
    virtual const std::vector<Output>& outputs() const = 0;
    virtual void prepare(double sampleRate, int maxBlock) = 0;

    // Moves a setting while it plays. A setting that shapes its outputs is fixed when it is made. Returns why it cannot be set,
    // or nothing.
    virtual std::optional<std::string> set(std::string_view setting, double value) = 0;

    // Writes `samples` samples into each channel of each output, outputs in order: channels[0], channels[1]...
    virtual void render(std::span<const Note> notes, float* const* channels, int samples) = 0;

    // Every sounding note stops at once.
    virtual void silence() = 0;

    int channelCount() const;
};

// The instruments there are, by the catalog's kind, made with their settings. The test instruments stand in until Junk
// Synth's are brought over.
std::unique_ptr<Instrument> makeInstrument(std::string_view id, const Settings& settings = {});
std::vector<std::string_view> instrumentIds();

} // namespace cygnus::engine
