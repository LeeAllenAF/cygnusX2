#pragma once

#include "core/Audio.h"
#include "core/Operation.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <memory>
#include <string>
#include <variant>

// The project's audio on disk: 32-bit float WAV files in its audio folder.
namespace cygnus::files {

juce::File audioFolder(const juce::File& projectFolder);

// A file name in a folder that is not taken yet: "Vocal 1.wav", then "Vocal 2.wav".
std::string freeFileName(const juce::File& folder, const std::string& stem);

std::variant<std::shared_ptr<const AudioData>, Error> readAudio(const juce::File& file);
std::optional<Error> writeAudio(const juce::File& file, const AudioData& audio);

// Writes a recording as it arrives, block by block, so a crash keeps what was played. Use it on the message thread, never
// on the audio thread.
class AudioFileWriter
{
public:
    AudioFileWriter(const juce::File& file, double sampleRate, int channels);
    ~AudioFileWriter();

    bool ok() const { return writer_ != nullptr; }
    void write(const float* const* channels, int frames);
    std::int64_t frames() const { return frames_; }
    const juce::File& file() const { return file_; }

    // Finishes the file. Writing afterwards does nothing.
    void close();

private:
    juce::File file_;
    std::unique_ptr<juce::AudioFormatWriter> writer_;
    int channels_ = 0;
    std::int64_t frames_ = 0;
};

} // namespace cygnus::files
