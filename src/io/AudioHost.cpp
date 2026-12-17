#include "io/AudioHost.h"

#include "core/Log.h"

namespace cygnus::io {

namespace {

std::string text(const juce::String& from)
{
    return from.toStdString();
}

} // namespace

AudioHost::AudioHost(engine::Engine& engine, juce::File settings) : engine_(engine), settings_(std::move(settings)) {}

AudioHost::~AudioHost()
{
    close();
}

juce::String AudioHost::open()
{
    // Two inputs to record from to begin with, more if chosen in the settings; two outputs, the pair the master plays to.
    const auto saved = juce::XmlDocument::parse(settings_);
    const auto problem = devices_.initialise(2, 2, saved.get(), true);
    devices_.addAudioCallback(this);
    devices_.addMidiInputDeviceCallback({}, this);
    devices_.addChangeListener(this);
    open_ = true;
    if (problem.isNotEmpty())
        log::error("audio", "device_failed", { { "message", text(problem) } });
    return problem;
}

void AudioHost::close()
{
    if (!open_)
        return;
    open_ = false;
    devices_.removeChangeListener(this);
    devices_.removeMidiInputDeviceCallback({}, this);
    devices_.removeAudioCallback(this);
    devices_.closeAudioDevice();
}

juce::String AudioHost::describe()
{
    auto* device = devices_.getCurrentAudioDevice();
    if (device == nullptr)
        return "No audio device";
    return device->getName() + " (" + device->getTypeName() + "), " + juce::String(device->getCurrentSampleRate(), 0) + " Hz, "
           + juce::String(device->getCurrentBufferSizeSamples()) + " samples";
}

int AudioHost::xruns()
{
    auto* device = devices_.getCurrentAudioDevice();
    return device == nullptr ? 0 : device->getXRunCount();
}

void AudioHost::audioDeviceIOCallbackWithContext(const float* const* inputs, int inputCount, float* const* outputs, int outputCount, int samples,
                                                 const juce::AudioIODeviceCallbackContext&)
{
    if (outputCount > 0)
        engine_.process(inputs, inputCount, outputs, outputCount, samples);
}

void AudioHost::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    engine_.prepare(device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples());
    log::info("audio", "device_started",
              { { "device", text(device->getName()) },
                { "type", text(device->getTypeName()) },
                { "sample_rate", device->getCurrentSampleRate() },
                { "block", static_cast<std::int64_t>(device->getCurrentBufferSizeSamples()) },
                { "inputs", static_cast<std::int64_t>(device->getActiveInputChannels().countNumberOfSetBits()) },
                { "input_latency_ms", 1000.0 * device->getInputLatencyInSamples() / device->getCurrentSampleRate() },
                { "output_latency_ms", 1000.0 * device->getOutputLatencyInSamples() / device->getCurrentSampleRate() } });
}

void AudioHost::audioDeviceStopped()
{
    log::info("audio", "device_stopped");
}

void AudioHost::audioDeviceError(const juce::String& message)
{
    log::error("audio", "device_error", { { "message", text(message) } });
}

void AudioHost::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    // On the thread that reads MIDI. A note on with no velocity is a note off.
    const auto track = trackToPlay_.load();
    if (track == 0)
        return;
    if (message.isNoteOn())
        engine_.midiNote(track, message.getNoteNumber(), message.getFloatVelocity(), true);
    else if (message.isNoteOff())
        engine_.midiNote(track, message.getNoteNumber(), 0.0f, false);
}

void AudioHost::changeListenerCallback(juce::ChangeBroadcaster*)
{
    // The person chose another device or MIDI input: keep it for next time.
    if (const auto state = devices_.createStateXml())
        if (settings_.getParentDirectory().createDirectory())
            state->writeTo(settings_);
    juce::StringArray inputs;
    for (const auto& input : juce::MidiInput::getAvailableDevices())
        if (devices_.isMidiInputDeviceEnabled(input.identifier))
            inputs.add(input.name);
    log::info("audio", "devices_changed", { { "audio", text(describe()) }, { "midi_inputs", text(inputs.joinIntoString(", ")) } });
}

} // namespace cygnus::io
