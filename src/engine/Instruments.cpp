#include "engine/Instrument.h"

#include "engine/Settings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace cygnus::engine {

namespace {

constexpr float twoPi = 2.0f * std::numbers::pi_v<float>;

double frequencyOf(int note)
{
    return 440.0 * std::pow(2.0, (note - 69) / 12.0);
}

// Renders the stretches between notes, handing each note to `start` at its sample.
template <typename Start, typename Render>
void inTurn(std::span<const Note> notes, int samples, Start&& start, Render&& render)
{
    int at = 0;
    for (const auto& note : notes)
    {
        const auto until = std::clamp(note.offset, at, samples);
        if (until > at)
            render(at, until - at);
        start(note);
        at = until;
    }
    if (samples > at)
        render(at, samples - at);
}

// A plain polyphonic synth: a sine and a softer octave above, with a short attack and release. Enough to hear that notes
// arrive, at the pitch and time they should.
class TestSynth final : public Instrument
{
public:
    explicit TestSynth(const Settings& settings) { settings_.setAll(settings); }

    std::string_view id() const override { return "test-synth"; }
    const std::vector<Output>& outputs() const override { return outputs_; }
    std::optional<std::string> set(std::string_view setting, double value) override { return settings_.set(setting, value); }

    void prepare(double sampleRate, int) override
    {
        sampleRate_ = sampleRate;
        silence();
    }

    void render(std::span<const Note> notes, float* const* channels, int samples) override
    {
        // The settings, as they are for this block: level, attack, release, octave, in the catalog's order.
        gain_ = settings_[0] <= -60.0 ? 0.0f : static_cast<float>(std::pow(10.0, settings_[0] / 20.0));
        attackStep_ = static_cast<float>(1000.0 / (settings_[1] * sampleRate_));
        releaseStep_ = static_cast<float>(1000.0 / (settings_[2] * sampleRate_));
        octave_ = static_cast<float>(settings_[3]);
        std::fill_n(channels[0], samples, 0.0f);
        inTurn(
            notes, samples, [this](const Note& note) { start(note); },
            [&](int from, int count) {
                for (auto& voice : voices_)
                    if (voice.level > 0.0f || voice.held)
                        play(voice, channels[0] + from, count);
            });
        std::copy_n(channels[0], samples, channels[1]);
    }

    void silence() override
    {
        for (auto& voice : voices_)
            voice = {};
    }

private:
    struct Voice
    {
        int note = -1;
        bool held = false;
        float level = 0.0f, velocity = 0.0f, phase = 0.0f, step = 0.0f;
    };

    void start(const Note& note)
    {
        if (!note.on)
        {
            for (auto& voice : voices_)
                if (voice.note == note.number)
                    voice.held = false;
            return;
        }
        // A free voice, or else the quietest.
        auto* voice = &*std::min_element(voices_.begin(), voices_.end(), [](const Voice& a, const Voice& b) {
            return (a.held ? 2.0f : a.level) < (b.held ? 2.0f : b.level);
        });
        *voice = { note.number, true, voice->note == note.number ? voice->level : 0.0f, note.velocity, 0.0f,
                   static_cast<float>(frequencyOf(note.number) / sampleRate_) };
    }

    void play(Voice& voice, float* out, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            voice.level = voice.held ? std::min(1.0f, voice.level + attackStep_) : std::max(0.0f, voice.level - releaseStep_);
            const auto sample = std::sin(twoPi * voice.phase) + octave_ * std::sin(2.0f * twoPi * voice.phase);
            out[i] += 0.15f * gain_ * voice.velocity * voice.level * sample;
            voice.phase += voice.step;
            voice.phase -= std::floor(voice.phase);
        }
        if (!voice.held && voice.level <= 0.0f)
            voice.note = -1;
    }

    std::vector<Output> outputs_ { { "Out", 2 } };
    std::array<Voice, 16> voices_ {};
    SettingValues settings_ { *instrumentCalled("test-synth") };
    double sampleRate_ = 48000.0;
    float attackStep_ = 0.0f, releaseStep_ = 0.0f, gain_ = 1.0f, octave_ = 0.3f;
};

// Four drums made from sines and noise, on notes 36 (kick), 38 (snare), 42 (hat) and 39 (clap): enough to show a kit whose
// pads go to outputs of their own. Pad n plays on output n modulo the number of outputs.
class TestKit final : public Instrument
{
public:
    explicit TestKit(const Settings& settings)
    {
        settings_.setAll(settings);
        // Its outputs are the catalog's, for these settings.
        for (const auto& output : instrumentOutputs(settings_.module(), settings))
            outputs_.push_back({ output.name, output.channels });
    }

    std::string_view id() const override { return "test-kit"; }
    const std::vector<Output>& outputs() const override { return outputs_; }

    // The number of outputs is fixed when the kit is made; a new number makes a new kit.
    std::optional<std::string> set(std::string_view setting, double value) override
    {
        return setting == "outputs" ? std::optional<std::string> { "The kit's outputs are fixed when it is made." } : settings_.set(setting, value);
    }

    void prepare(double sampleRate, int) override
    {
        sampleRate_ = static_cast<float>(sampleRate);
        silence();
    }

    void render(std::span<const Note> notes, float* const* channels, int samples) override
    {
        gain_ = settings_[0] <= -60.0 ? 0.0f : static_cast<float>(std::pow(10.0, settings_[0] / 20.0));
        for (int c = 0; c < channelCount(); ++c)
            std::fill_n(channels[c], samples, 0.0f);
        inTurn(
            notes, samples, [this](const Note& note) { start(note); },
            [&](int from, int count) {
                for (std::size_t pad = 0; pad < pads_.size(); ++pad)
                {
                    auto& hit = pads_[pad];
                    if (hit.left <= 0)
                        continue;
                    const auto output = static_cast<int>(pad % outputs_.size());
                    play(pad, hit, channels[2 * output] + from, channels[2 * output + 1] + from, count);
                }
            });
    }

    void silence() override
    {
        for (auto& pad : pads_)
            pad = {};
    }

private:
    struct Hit
    {
        int left = 0, age = 0;
        float velocity = 0.0f, phase = 0.0f;
    };

    static constexpr std::array<int, 4> padNotes { 36, 38, 42, 39 };

    void start(const Note& note)
    {
        if (!note.on)
            return;
        const auto found = std::find(padNotes.begin(), padNotes.end(), note.number);
        if (found == padNotes.end())
            return;
        pads_[static_cast<std::size_t>(found - padNotes.begin())] = { static_cast<int>(0.4f * sampleRate_), 0, note.velocity, 0.0f };
    }

    float noise()
    {
        // xorshift: random enough for a hat, and no allocation or lock.
        seed_ ^= seed_ << 13;
        seed_ ^= seed_ >> 17;
        seed_ ^= seed_ << 5;
        return static_cast<float>(seed_) / 2147483648.0f - 1.0f;
    }

    void play(std::size_t pad, Hit& hit, float* left, float* right, int count)
    {
        for (int i = 0; i < count && hit.left > 0; ++i, --hit.left, ++hit.age)
        {
            const auto t = static_cast<float>(hit.age) / sampleRate_;
            float sample = 0.0f;
            switch (pad)
            {
                case 0: // kick: a sine falling from 150 to 50 Hz
                    hit.phase += (50.0f + 100.0f * std::exp(-t * 30.0f)) / sampleRate_;
                    sample = std::sin(twoPi * hit.phase) * std::exp(-t * 9.0f);
                    break;
                case 1: // snare: noise over a 180 Hz tone
                    hit.phase += 180.0f / sampleRate_;
                    sample = (0.6f * noise() + 0.4f * std::sin(twoPi * hit.phase)) * std::exp(-t * 22.0f);
                    break;
                case 2: // hat: short noise
                    sample = 0.5f * noise() * std::exp(-t * 60.0f);
                    break;
                default: // clap: noise in three quick bursts
                    sample = 0.7f * noise() * std::exp(-std::fmod(t, 0.012f) * 300.0f) * (t < 0.036f ? 1.0f : std::exp(-(t - 0.036f) * 25.0f));
                    break;
            }
            hit.phase -= std::floor(hit.phase);
            left[i] += 0.6f * gain_ * hit.velocity * sample;
            right[i] += 0.6f * gain_ * hit.velocity * sample;
        }
    }

    std::vector<Output> outputs_;
    SettingValues settings_ { *instrumentCalled("test-kit") };
    std::array<Hit, 4> pads_ {};
    float sampleRate_ = 48000.0f, gain_ = 1.0f;
    std::uint32_t seed_ = 0x9E3779B9u;
};

} // namespace

int Instrument::channelCount() const
{
    int count = 0;
    for (const auto& output : outputs())
        count += output.channels;
    return count;
}

std::unique_ptr<Instrument> makeInstrument(std::string_view id, const Settings& settings)
{
    if (id == "test-synth")
        return std::make_unique<TestSynth>(settings);
    if (id == "test-kit")
        return std::make_unique<TestKit>(settings);
    return nullptr;
}

std::vector<std::string_view> instrumentIds()
{
    std::vector<std::string_view> ids;
    for (const auto& module : instrumentCatalog())
        ids.push_back(module.kind);
    return ids;
}

} // namespace cygnus::engine
