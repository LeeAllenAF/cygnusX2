#pragma once

#include "core/Audio.h"
#include "core/Project.h"
#include "engine/Fifo.h"
#include "engine/Transport.h"

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace cygnus::engine {

struct Plan;
struct TrackPlan;
struct TrackState;
struct MixState;
struct GridState;

// How the engine is doing, for the window, the log and agents.
struct Readout
{
    bool playing = false;
    bool recording = false;
    double ticks = 0.0;
    float load = 0.0f;     // the last block's time against its budget: 1 is all of it
    float peakLoad = 0.0f; // the highest since resetPeak()
    std::uint64_t overloads = 0; // blocks that took longer than their budget
    std::uint64_t blocks = 0;
    std::uint64_t captureOverruns = 0; // recorded blocks lost because the message thread fell behind
    double sampleRate = 0.0;
    int maxBlock = 0;
};

// When recording began or ended. `frames` counts every frame captured since the engine was made, so the message thread
// knows where one take ends in the stream of captured input.
struct RecordEvent
{
    bool started = true;
    double ticks = 0.0;
    std::int64_t frames = 0;
    int channels = 0; // the input channels captured, interleaved
};

// A note played to an armed instrument track while recording, where it was played.
struct RecordedNote
{
    std::uint64_t track = 0;
    double ticks = 0.0;
    std::uint8_t number = 0;
    float velocity = 0.0f;
    bool on = true;
};

// What a track plays: its song lane, a clip of the live view, or nothing until it goes back to the song or another launch.
struct TrackPlay
{
    enum class What : std::uint8_t
    {
        song,
        clip,
        stopped,
    };
    What what = What::song;
    std::uint64_t clip = 0; // while it plays a clip
    bool waiting = false;   // a launch waits for its moment, and then it plays `next`
    What next = What::song;
    std::uint64_t nextClip = 0;
};

// "song", "stopped" or "clip:7", for the log, the window and agents.
std::string toText(TrackPlay::What what, std::uint64_t clip);

// Plays a project: regions, launched clips and played notes through instruments and track grids, tracks into busses and the
// master, with the transport and the click; records the interface's inputs and played notes.
//
// The message thread makes a Plan from the project and hands it over through an atomic pointer; the audio thread takes it
// at the start of a block and hands the old one back through a queue, for the message thread to free. So the audio thread
// never allocates, frees, locks or waits. What instruments and grids remember (voices, echoes) lives in states that outlast
// a plan, so a change to the project does not cut the sound.
class Engine
{
public:
    static constexpr int captureChannels = 8;     // the most inputs recorded at once
    static constexpr int captureSeconds = 10;     // how far the message thread may fall behind while recording, at 48 kHz

    // An offline engine, such as a bounce's, says nothing in the log: its "prepared" would read as the device changing.
    explicit Engine(bool offline = false);
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Before playing, and whenever the audio device changes. Safe from the device's own thread before it starts calling
    // process(), as audio devices do.
    void prepare(double sampleRate, int maxBlock);

    // Whether update() is wanted: after prepare(), until it has run.
    bool needsUpdate() const { return needsUpdate_.load(); }

    // Makes what the audio thread plays from a project, on the message thread, with the recordings' samples found through
    // `audio`. Returns what cannot be played, such as an instrument that does not exist or a recording not loaded.
    std::vector<std::string> update(const Project& project, const AudioLookup& audio = {});

    // From the message thread; the audio thread acts on them at its next block.
    void play();
    void stop();
    void locate(Ticks ticks);
    void setLoop(Ticks from, Ticks to, bool on);
    void setClick(bool on);
    void setRecording(bool on); // starts playing too, if stopped
    void note(std::uint64_t track, int number, float velocity, bool on);

    // The live view, from the message thread. A launched clip takes its track over until it goes back to the song: the
    // track's regions are not played meanwhile. Each waits for the next multiple of the project's launch quantize on the
    // song's time line; a launch while stopped starts the transport and happens at once.
    void launchClip(std::uint64_t track, std::uint64_t clip); // plays from its start and loops
    void launchScene(std::uint64_t scene);                    // every clip in the row; tracks with none there play on
    void stopClip(std::uint64_t track);                       // silent until it goes back to the song or another launch
    void backToSong(std::uint64_t track);                     // 0 for every track

    // What a track plays, as the audio thread last left it. On the message thread.
    TrackPlay plays(std::uint64_t track) const;

    // From the thread that reads MIDI, and only that one.
    void midiNote(std::uint64_t track, int number, float velocity, bool on);

    // On the message thread, often: frees what the audio thread has let go of, and collects what was recorded.
    void tidy();
    std::vector<RecordEvent> recordEvents();
    std::vector<RecordedNote> recordedNotes();
    // Up to `frames` frames of captured input, interleaved, `channels` a frame. Returns how many it read.
    int readCapture(float* into, int frames, int channels);

    Readout readout() const;
    void resetPeak() { peakLoad_.store(0.0f); }

    // On the audio thread: `samples` samples from the device's inputs into its outputs.
    void process(const float* const* inputs, int inputChannels, float* const* outputs, int outputChannels, int samples);

private:
    struct Command
    {
        enum class Kind : std::uint8_t
        {
            play,
            stop,
            locate,
            loop,
            click,
            record,
            note,
            launch, // `track` (0 for every one) to play `target`: a clip's id, the song or nothing
            scene,  // every track with a clip in the scene `target` plays it
        };
        Kind kind = Kind::play;
        double from = 0.0, to = 0.0;
        bool on = false;
        std::uint64_t track = 0;
        std::uint8_t number = 0;
        float velocity = 0.0f;
        std::uint64_t target = 0;
    };

    // Input samples, captured on the audio thread and read on the message thread: one writer, one reader, never waiting.
    class Capture
    {
    public:
        explicit Capture(std::size_t capacity) : samples_(capacity) {}
        bool write(const float* const* inputs, int channels, int frames);
        int read(float* into, int frames, int channels);

    private:
        std::vector<float> samples_;
        std::atomic<std::size_t> write_ { 0 }, read_ { 0 };
    };

    void handle(const Command& command);
    void render(const float* const* inputs, int inputChannels, float* const* outputs, int outputChannels, int offset, int samples);
    void startOrStopTake(int inputChannels);
    void startPlaying();
    void ask(TrackPlan& track, std::uint64_t next);
    void asked(const char* what, std::uint64_t track, std::uint64_t clip, std::uint64_t scene);

    bool offline_ = false;
    std::atomic<double> sampleRate_ { 48000.0 };
    std::atomic<int> maxBlock_ { 512 };
    std::atomic<bool> needsUpdate_ { true };

    std::atomic<Plan*> next_ { nullptr };
    Fifo<Plan*, 64> retired_;
    Fifo<Command, 1024> commands_, midi_;
    Fifo<RecordEvent, 64> recordEvents_;
    Fifo<RecordedNote, 4096> recordedNotes_;
    Capture capture_ { static_cast<std::size_t>(captureChannels * captureSeconds * 48000) };

    // The message thread's: what outlasts a plan, by id.
    std::map<std::uint64_t, std::shared_ptr<TrackState>> tracks_;
    std::map<std::uint64_t, std::shared_ptr<MixState>> busses_;
    std::shared_ptr<MixState> master_;
    std::map<std::uint64_t, std::shared_ptr<GridState>> trackGrids_, busGrids_;
    std::shared_ptr<GridState> masterGrid_;
    Ticks launchQuantize_ = 0; // the project's, for the log

    // The audio thread's.
    Plan* current_ = nullptr;
    Transport transport_;
    bool startedNow_ = false; // the transport started in this block's commands, so launches happen at once
    double lastTicks_ = -1.0;   // where the last block ended, to notice a jump
    bool wasPlaying_ = false;
    bool recordWanted_ = false; // asked for
    bool takeOpen_ = false;     // a take is being captured
    int takeChannels_ = 0;
    std::int64_t captured_ = 0;
    struct Click
    {
        bool on = false;
        int left = 0, length = 1;
        float phase = 0.0f, step = 0.0f, level = 0.0f;
    } click_;

    // Written by the audio thread, read by anyone.
    std::atomic<bool> playing_ { false }, recording_ { false };
    std::atomic<double> ticks_ { 0.0 };
    std::atomic<float> load_ { 0.0f }, peakLoad_ { 0.0f };
    std::atomic<std::uint64_t> overloads_ { 0 }, blocks_ { 0 }, overruns_ { 0 };
};

// A stretch of the song's time line.
struct Span
{
    Ticks from = 0;
    Ticks to = 0;
};

// Where a track's regions sound: their stretches in time order, those less than `tailSeconds` apart joined, since what
// rings on after one would run into the next.
std::vector<Span> soundingSpans(const Project& project, std::uint64_t track, double tailSeconds);

// Renders one track alone, through its grid and fader, from `from` for `seconds`, faster than real time: a bounce. The
// result is stereo at `sampleRate`.
AudioData renderTrack(const Project& project, const AudioLookup& audio, std::uint64_t track, Ticks from, double seconds, double sampleRate);

} // namespace cygnus::engine
