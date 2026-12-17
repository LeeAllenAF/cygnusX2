#pragma once

#include "engine/Engine.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <cstdint>

namespace cygnus::io {

// The audio interface and the MIDI inputs, for the engine. Any device works, and none is known by name: what a rig adds
// comes later. MIDI inputs stay closed until the person enables them in the settings, because opening a keyboard's port
// that another program holds can leave it silent.
class AudioHost final : private juce::AudioIODeviceCallback, private juce::MidiInputCallback, private juce::ChangeListener
{
public:
    // `settings` is where the chosen devices are kept between runs.
    AudioHost(engine::Engine& engine, juce::File settings);
    ~AudioHost() override;

    // Opens the devices used last time, or the system's default output. Returns why it could not, or nothing.
    juce::String open();
    void close();

    juce::AudioDeviceManager& devices() { return devices_; }

    // The track that MIDI input plays, or 0 for none.
    void setTrackToPlay(std::uint64_t track) { trackToPlay_.store(track); }

    // "Studio 68c (ASIO), 48000 Hz, 256 samples", or why there is no device.
    juce::String describe();
    int xruns();

private:
    void audioDeviceIOCallbackWithContext(const float* const* inputs, int inputCount, float* const* outputs, int outputCount, int samples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;
    void audioDeviceError(const juce::String& message) override;
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    engine::Engine& engine_;
    juce::File settings_;
    juce::AudioDeviceManager devices_;
    std::atomic<std::uint64_t> trackToPlay_ { 0 };
    bool open_ = false;
};

} // namespace cygnus::io
