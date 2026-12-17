#include "files/AudioFiles.h"

#include "core/Log.h"

namespace cygnus::files {

namespace {

constexpr int readChunk = 1 << 16;

std::unique_ptr<juce::AudioFormatWriter> openWriter(const juce::File& file, double sampleRate, int channels)
{
    if (!file.getParentDirectory().createDirectory())
        return nullptr;
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
    if (!static_cast<juce::FileOutputStream&>(*stream).openedOk())
        return nullptr;
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions {}
                             .withSampleRate(sampleRate)
                             .withNumChannels(channels)
                             .withBitsPerSample(32)
                             .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
    return wav.createWriterFor(stream, options);
}

} // namespace

juce::File audioFolder(const juce::File& projectFolder)
{
    return projectFolder.getChildFile("audio");
}

std::string freeFileName(const juce::File& folder, const std::string& stem)
{
    // Characters Windows refuses in a file name become dashes.
    auto safe = juce::File::createLegalFileName(juce::String::fromUTF8(stem.c_str())).trim();
    if (safe.isEmpty())
        safe = "Recording";
    for (int number = 1;; ++number)
    {
        const auto name = safe + " " + juce::String(number) + ".wav";
        if (!folder.getChildFile(name).exists())
            return name.toStdString();
    }
}

std::variant<std::shared_ptr<const AudioData>, Error> readAudio(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (!reader)
        return Error { "bad-audio", "The audio file " + file.getFullPathName().toStdString() + " could not be read." };

    auto audio = std::make_shared<AudioData>();
    audio->sampleRate = reader->sampleRate;
    const auto channels = static_cast<int>(reader->numChannels);
    audio->channels.assign(static_cast<std::size_t>(channels), std::vector<float>(static_cast<std::size_t>(reader->lengthInSamples)));
    std::vector<float*> into(static_cast<std::size_t>(channels));
    for (juce::int64 at = 0; at < reader->lengthInSamples; at += readChunk)
    {
        const auto count = static_cast<int>(std::min<juce::int64>(readChunk, reader->lengthInSamples - at));
        for (int c = 0; c < channels; ++c)
            into[static_cast<std::size_t>(c)] = audio->channels[static_cast<std::size_t>(c)].data() + at;
        if (!reader->read(into.data(), channels, at, count))
            return Error { "bad-audio", "The audio file " + file.getFullPathName().toStdString() + " ends early." };
    }
    return std::shared_ptr<const AudioData> { std::move(audio) };
}

std::optional<Error> writeAudio(const juce::File& file, const AudioData& audio)
{
    AudioFileWriter writer { file, audio.sampleRate, static_cast<int>(audio.channels.size()) };
    if (!writer.ok())
        return Error { "could-not-write", "The audio file " + file.getFullPathName().toStdString() + " could not be written." };
    std::vector<const float*> from;
    for (const auto& channel : audio.channels)
        from.push_back(channel.data());
    for (std::int64_t at = 0; at < audio.frames(); at += readChunk)
    {
        std::vector<const float*> chunk;
        for (const auto* channel : from)
            chunk.push_back(channel + at);
        writer.write(chunk.data(), static_cast<int>(std::min<std::int64_t>(readChunk, audio.frames() - at)));
    }
    writer.close();
    return std::nullopt;
}

AudioFileWriter::AudioFileWriter(const juce::File& file, double sampleRate, int channels)
    : file_(file), writer_(openWriter(file, sampleRate, channels)), channels_(channels)
{
    if (!writer_)
        log::error("files", "audio_write_failed", { { "file", file.getFullPathName().toStdString() } });
}

AudioFileWriter::~AudioFileWriter()
{
    close();
}

void AudioFileWriter::write(const float* const* channels, int frames)
{
    if (writer_ && frames > 0 && writer_->writeFromFloatArrays(channels, channels_, frames))
        frames_ += frames;
}

void AudioFileWriter::close()
{
    if (!writer_)
        return;
    writer_->flush();
    writer_.reset(); // writes the header with the final length
}

} // namespace cygnus::files
