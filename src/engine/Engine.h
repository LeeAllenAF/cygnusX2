#pragma once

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
struct TrackState;
struct MixState;

// How the engine is doing, for the window, the log and agents.
struct Readout
{
    bool playing = false;
    double ticks = 0.0;
    float load = 0.0f;     // the last block's time against its budget: 1 is all of it
    float peakLoad = 0.0f; // the highest since resetPeak()
    std::uint64_t overloads = 0; // blocks that took longer than their budget
    std::uint64_t blocks = 0;
    double sampleRate = 0.0;
    int maxBlock = 0;
};

// Plays a project: instruments into track grids, tracks into busses and the master, with the transport and the click.
//
// The message thread makes a Plan from the project and hands it over through an atomic pointer; the audio thread takes it
// at the start of a block and hands the old one back through a queue, for the message thread to free. So the audio thread
// never allocates, frees, locks or waits. What instruments and grids remember (voices, echoes) lives in states that outlast
// a plan, so a change to the project does not cut the sound.
class Engine
{
public:
    Engine();
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Before playing, and whenever the audio device changes. Safe from the device's own thread before it starts calling
    // process(), as audio devices do.
    void prepare(double sampleRate, int maxBlock);

    // Whether update() is wanted: after prepare(), until it has run.
    bool needsUpdate() const { return needsUpdate_.load(); }

    // Makes what the audio thread plays from a project, on the message thread. Returns what cannot be played, such as an
    // instrument that does not exist.
    std::vector<std::string> update(const Project& project);

    // From the message thread; the audio thread acts on them at its next block.
    void play();
    void stop();
    void locate(Ticks ticks);
    void setLoop(Ticks from, Ticks to, bool on);
    void setClick(bool on);
    void note(std::uint64_t track, int number, float velocity, bool on);

    // From the thread that reads MIDI, and only that one.
    void midiNote(std::uint64_t track, int number, float velocity, bool on);

    // On the message thread, often: frees what the audio thread has let go of.
    void tidy();

    Readout readout() const;
    void resetPeak() { peakLoad_.store(0.0f); }

    // On the audio thread: `samples` samples into the device's output channels.
    void process(float* const* outputs, int channels, int samples);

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
            note,
        };
        Kind kind = Kind::play;
        double from = 0.0, to = 0.0;
        bool on = false;
        std::uint64_t track = 0;
        std::uint8_t number = 0;
        float velocity = 0.0f;
    };

    void handle(const Command& command);
    void render(float* const* outputs, int channels, int offset, int samples);

    std::atomic<double> sampleRate_ { 48000.0 };
    std::atomic<int> maxBlock_ { 512 };
    std::atomic<bool> needsUpdate_ { true };

    std::atomic<Plan*> next_ { nullptr };
    Fifo<Plan*, 64> retired_;
    Fifo<Command, 1024> commands_, midi_;

    // The message thread's: what outlasts a plan, by id.
    std::map<std::uint64_t, std::shared_ptr<TrackState>> tracks_;
    std::map<std::uint64_t, std::shared_ptr<MixState>> busses_;
    std::shared_ptr<MixState> master_;

    // The audio thread's.
    Plan* current_ = nullptr;
    Transport transport_;
    struct Click
    {
        bool on = false;
        int left = 0, length = 1;
        float phase = 0.0f, step = 0.0f, level = 0.0f;
    } click_;

    // Written by the audio thread, read by anyone.
    std::atomic<bool> playing_ { false };
    std::atomic<double> ticks_ { 0.0 };
    std::atomic<float> load_ { 0.0f }, peakLoad_ { 0.0f };
    std::atomic<std::uint64_t> overloads_ { 0 }, blocks_ { 0 };
};

} // namespace cygnus::engine
