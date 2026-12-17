#pragma once

#include "core/History.h"
#include "engine/Engine.h"
#include "files/AudioFiles.h"
#include "files/ProjectFiles.h"
#include "io/AudioHost.h"
#include "io/SilentClock.h"

#include <juce_events/juce_events.h>

#include <map>
#include <memory>

namespace cygnus {

// What the app plays: the project in its folder, its history, the recordings' audio, the engine and the audio devices. One
// a run.
class Studio final : private juce::Timer
{
public:
    // With devices, the project lives in `folder`, or Music/CygnusX2/Projects/Untitled if none is given, and opens again next
    // time. Without devices the engine runs on a silent clock instead (--silent and the smoke test), and the project lives
    // in `folder` if one is given; with none, for the smoke test, nothing is opened, read or written.
    explicit Studio(bool withDevices, juce::File folder = {});
    ~Studio() override;

    engine::Engine& engine() { return engine_; }
    io::AudioHost* host() { return host_.get(); }
    const Project& project() const { return project_; }
    History& history() { return history_; }
    std::shared_ptr<const AudioData> audio(std::uint64_t recording) const; // a recording's samples, if loaded

    // The demo tracks, until the window can make tracks: their ids, or 0.
    std::uint64_t synthTrack() const;
    std::uint64_t kitTrack() const;
    std::uint64_t audioTrack() const;

    void playOrStop();
    void backToStart();
    void toggleClick();
    bool clickOn() const { return click_; }
    void toggleRecording();
    void toggleArmed(std::uint64_t track);
    void toggleMonitor(std::uint64_t track);
    // Puts an echo on a track's grid, or takes it off: the first grid to hear, until the window can edit grids.
    void toggleEcho(std::uint64_t track);
    void bounce(std::uint64_t track);

    // The live view, until the window has one. Rows are counted from 0.
    void launchScene(std::size_t row);
    void backToSong(); // every track
    void stopClip(std::uint64_t track);
    void toSong(std::uint64_t track, std::size_t row); // the track's clip in that row into the song at the playhead

    void undo();
    void redo();
    void save();

    const juce::String& deviceProblem() const { return problem_; }
    const juce::String& message() const { return message_; } // what happened last, in a sentence

private:
    // A file being written for one armed audio track while recording.
    struct Writer
    {
        std::uint64_t track = 0;
        int input = 0, channels = 0;
        std::string name;
        std::unique_ptr<files::AudioFileWriter> file;
    };

    struct Take
    {
        bool open = false;
        double start = 0.0;
        int channels = 0;      // the input channels captured, interleaved
        std::int64_t read = 0; // frames read from the engine, counted as it counts them
        std::vector<Writer> writers;
        std::vector<engine::RecordedNote> notes;
    };

    void timerCallback() override;
    void changed();
    void loadAudio();
    AudioLookup lookup();
    void startTake(const engine::RecordEvent& event);
    void drain(std::int64_t until);
    void finishTake(const engine::RecordEvent& event);
    void say(const juce::String& text);

    juce::File folder_;
    Project project_;
    History history_ { project_ };
    std::unique_ptr<files::Journal> journal_;
    std::map<std::uint64_t, std::shared_ptr<const AudioData>> audio_;
    engine::Engine engine_;
    std::unique_ptr<io::AudioHost> host_;
    std::unique_ptr<io::SilentClock> clock_; // in place of the devices, when there are none
    juce::String problem_, message_;
    bool click_ = false;
    int sinceMetrics_ = 0;
    Take take_;
    std::vector<float> interleaved_;
    std::vector<std::vector<float>> planar_;
};

} // namespace cygnus
