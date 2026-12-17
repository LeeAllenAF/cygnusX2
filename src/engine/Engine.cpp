#include "engine/Engine.h"

#include "core/Log.h"
#include "engine/Buffer.h"
#include "engine/Grid.h"
#include "engine/Instrument.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <numbers>
#include <tuple>
#include <utility>

#if defined(_M_X64) || defined(__x86_64__) || defined(__SSE2__)
#include <xmmintrin.h>
#define CYGNUS_SSE 1
#endif

namespace cygnus::engine {

namespace {

// What a track plays in the live view, as one number the audio thread can share: the song, a clip's id, or nothing.
constexpr std::uint64_t playsSong = 0;
constexpr std::uint64_t playsNothing = std::numeric_limits<std::uint64_t>::max();
constexpr std::uint64_t nothingWaiting = playsNothing - 1;
constexpr double atOnce = -std::numeric_limits<double>::infinity();

// How near, in samples, a position must come to a sample to count as on it. A position summed block after block carries
// rounding, and without this a note or a clip due exactly on a sample can land one early or one late.
constexpr double nudge = 1e-6;

} // namespace

// What a track plays in the live view. The audio thread's alone: it outlasts plans, and moves to a track's new state.
struct Live
{
    std::uint64_t now = playsSong;
    std::uint64_t next = nothingWaiting; // a launch waiting
    double at = 0.0;                     // where on the song's time line it happens
    double origin = 0.0;                 // where the playing clip's start falls on the time line; it moves with every jump,
                                         // so a clip plays on in its own time
};

// A track's instrument, and what its fader last was: what outlasts a plan. Its grid is apart, so a change to the grid does not
// cut the notes its instrument plays.
struct TrackState
{
    TrackKind kind = TrackKind::instrument;
    std::string instrumentId;
    std::string outputs; // the instrument's outputs as it was made: a kit set to fewer is made again
    double sampleRate = 0.0;
    int maxBlock = 0;
    std::unique_ptr<Instrument> instrument;
    Buffer source;                // what feeds the grid: the instrument's outputs, or an audio track's regions and input
    std::vector<Channels> points; // the grid's input points, into source
    Buffer stereo;
    float lastLeft = 0.0f, lastRight = 0.0f;
    std::array<bool, 128> sounding {}; // notes the track's regions or clips started and have not ended
    Live live;
    std::atomic<std::uint64_t> shownNow { playsSong }, shownNext { nothingWaiting }; // live, after each block, for anyone
    std::uint64_t loggedNow = playsSong;                                             // the message thread's: last logged
};

// A bus or the master: a stereo input, and what its fader last was.
struct MixState
{
    double sampleRate = 0.0;
    int maxBlock = 0;
    Buffer input;
    std::vector<Channels> points;
    Buffer stereo;
    float lastLeft = 0.0f, lastRight = 0.0f;
};

// A grid as built, and what it was built for: its settings move on it while it plays; anything else builds it again.
struct GridState
{
    std::string structure;
    double sampleRate = 0.0;
    int maxBlock = 0;
    std::unique_ptr<Grid> grid;
};

// Where a strip's sound goes: a bus, by its place in the plan, or the master (-1).
struct Route
{
    int bus = -1;
    float gain = 1.0f;
    bool preFader = false;
};

// An audio region, ready to play: where it starts in seconds, and its samples.
struct AudioPlay
{
    double startSeconds = 0.0;
    std::shared_ptr<const AudioData> data;
    std::int64_t offset = 0, frames = 0, fadeIn = 0, fadeOut = 0;
    float gain = 1.0f;
    bool reversed = false;
};

// A note of a region starting or ending, on the song's time line.
struct SequenceEvent
{
    Ticks at = 0;
    std::uint8_t number = 0;
    float velocity = 0.0f;
    bool on = true;
};

// A clip, ready to play: notes from its start, looping every `length` ticks, or a stretch of a recording, looping every
// `seconds` whatever the tempo.
struct ClipPlay
{
    std::uint64_t id = 0, scene = 0;
    Ticks length = 0;
    std::vector<SequenceEvent> sequence; // in time order, each in [0, length)
    AudioPlay audio;                     // starting at 0 seconds
    double seconds = 0.0;
};

struct TrackPlan
{
    std::uint64_t id = 0;
    std::shared_ptr<TrackState> state;
    std::shared_ptr<GridState> grid;
    float left = 1.0f, right = 1.0f;
    bool audible = true;
    int output = -1;
    std::vector<Route> sends;
    std::vector<AudioPlay> audio;          // an audio track's regions
    std::vector<SequenceEvent> sequence;   // an instrument track's regions, as notes starting and ending, in time order
    std::vector<ClipPlay> clips;           // its clips in the live view
    bool armed = false, monitor = false;
    int input = 0, inputChannels = 2;
    std::array<Note, 256> notes {};
    int noteCount = 0;
};

struct BusPlan
{
    std::uint64_t id = 0;
    std::shared_ptr<MixState> state;
    std::shared_ptr<GridState> grid;
    float left = 1.0f, right = 1.0f;
    bool audible = true;
    int output = -1;
    std::vector<Route> sends;
};

// Everything the audio thread plays, made on the message thread and never changed there once handed over. Busses come in an
// order where each comes before those it feeds.
struct Plan
{
    double sampleRate = 0.0;
    int maxBlock = 0;
    std::vector<TrackPlan> tracks;
    std::vector<BusPlan> busses;
    std::shared_ptr<MixState> master;
    std::shared_ptr<GridState> masterGrid;
    float masterGain = 1.0f;
    TempoMap tempos;
    MeterMap meters;
    Ticks launchQuantize = 0;
};

namespace {

// Numbers too small to matter, such as an echo fading out, are made 0 while a block plays: worked on as they are, they
// cost the processor many times more. The setting is put back afterwards.
class NoDenormals
{
public:
#if CYGNUS_SSE
    NoDenormals() : saved_(_mm_getcsr()) { _mm_setcsr(saved_ | 0x8040); } // flush to zero, and denormals are zero
    ~NoDenormals() { _mm_setcsr(saved_); }

private:
    unsigned int saved_;
#endif
};

// The frames of a recording that a region or clip may play: those asked for, but no more than the loaded samples hold. A
// file shorter than the project says would otherwise be read past its end.
std::int64_t framesHeld(const AudioData& data, std::int64_t offset, std::int64_t frames)
{
    auto held = std::numeric_limits<std::size_t>::max();
    for (const auto& channel : data.channels)
        held = std::min(held, channel.size());
    return std::clamp<std::int64_t>(static_cast<std::int64_t>(held) - offset, 0, frames);
}

float gainOf(double decibels)
{
    return decibels <= silentDb ? 0.0f : static_cast<float>(std::pow(10.0, decibels / 20.0));
}

// A stereo balance: the pan turns down the other side, and leaves the near one as it is.
std::pair<float, float> balanced(double levelDb, double pan)
{
    const auto gain = gainOf(levelDb);
    return { gain * static_cast<float>(pan > 0.0 ? 1.0 - pan : 1.0), gain * static_cast<float>(pan < 0.0 ? 1.0 + pan : 1.0) };
}

// Seconds at a position between ticks.
double secondsAt(const TempoMap& tempos, double ticks)
{
    const auto whole = static_cast<Ticks>(std::floor(ticks));
    return tempos.secondsAt(whole) + (ticks - static_cast<double>(whole)) / static_cast<double>(ticksPerQuarter) * 60.0 / tempos.at(whole);
}

std::vector<Port> portsOf(const std::vector<PortInfo>& infos)
{
    std::vector<Port> ports;
    for (const auto& info : infos)
        ports.push_back({ info.name, info.signal == PortSignal::audio ? Signal::audio : Signal::modulation, info.channels });
    return ports;
}

// A track's grid's input points, as the catalog says: its instrument's outputs, or one stereo point on an audio track.
std::vector<Port> pointsOf(const Track& track)
{
    if (track.kind == TrackKind::audio)
        return { { "in", Signal::audio, 2 } };
    const auto* module = instrumentCalled(track.instrument);
    return module == nullptr ? std::vector<Port> {} : portsOf(instrumentOutputs(*module, track.instrumentSettings));
}

std::string pointsKey(const std::vector<Port>& points)
{
    std::string key;
    for (const auto& point : points)
        key += point.name + ":" + std::to_string(point.channels) + (point.signal == Signal::audio ? "a;" : "m;");
    return key;
}

// What makes one built grid differ from another. Settings are not in it: they move on a grid while it plays.
std::string structureOf(const GridLayout& layout, const std::vector<Port>& points)
{
    auto key = pointsKey(points);
    if (layout.cables.empty())
        return key + "|through";
    key += "|";
    for (const auto& block : layout.blocks)
        key += std::to_string(block.id) + "=" + block.kind + ";";
    key += "|";
    for (const auto& cable : layout.cables)
        key += std::to_string(cable.from.block) + "." + std::to_string(cable.from.port) + ">" + std::to_string(cable.to.block) + "." + std::to_string(cable.to.port) + ";";
    return key;
}

// Builds a grid as the project has it. With no cables every point goes straight through. A grid the project allowed but
// the engine cannot build (it should not happen) plays straight through, and says why.
std::unique_ptr<Grid> buildGrid(const GridLayout& layout, std::vector<Port> points, double sampleRate, int maxBlock, std::string& problem)
{
    const auto count = static_cast<int>(points.size());
    GridSpec spec = GridSpec::through(count);
    if (!layout.cables.empty())
    {
        spec = {};
        for (const auto& block : layout.blocks)
            spec.blocks.push_back({ block.id, block.kind, { block.settings.begin(), block.settings.end() } });
        for (const auto& cable : layout.cables)
            spec.cables.push_back({ { cable.from.block, cable.from.port }, { cable.to.block, cable.to.port } });
    }
    auto built = Grid::build(spec, points, sampleRate, maxBlock);
    if (auto* grid = std::get_if<std::unique_ptr<Grid>>(&built))
        return std::move(*grid);
    problem = std::get<std::string>(built);
    return std::get<std::unique_ptr<Grid>>(Grid::build(GridSpec::through(count), std::move(points), sampleRate, maxBlock));
}

// Moves the settings of a grid that is already playing to what the project says.
void settle(Grid& grid, const GridLayout& layout)
{
    if (layout.cables.empty())
        return;
    for (const auto& block : layout.blocks)
        if (const auto* module = blockCalled(block.kind))
            for (const auto& setting : module->settings)
                grid.set(block.id, setting.name, valueOf(*module, block.settings, setting.name));
}

std::shared_ptr<TrackState> makeTrackState(const Track& track, double sampleRate, int maxBlock, std::string outputs)
{
    auto state = std::make_shared<TrackState>();
    state->kind = track.kind;
    state->instrumentId = track.instrument;
    state->outputs = std::move(outputs);
    state->sampleRate = sampleRate;
    state->maxBlock = maxBlock;
    if (track.kind == TrackKind::audio)
    {
        // An audio track's grid has one stereo point: its regions and, while monitoring, its input.
        state->source = Buffer { 2, maxBlock };
        state->points.push_back({ state->source.data(), 2 });
    }
    else if ((state->instrument = makeInstrument(track.instrument, track.instrumentSettings)))
    {
        state->instrument->prepare(sampleRate, maxBlock);
        state->source = Buffer { state->instrument->channelCount(), maxBlock };
        int at = 0;
        for (const auto& output : state->instrument->outputs())
        {
            state->points.push_back({ state->source.data() + at, output.channels });
            at += output.channels;
        }
    }
    state->stereo = Buffer { 2, maxBlock };
    return state;
}

std::shared_ptr<MixState> makeMixState(double sampleRate, int maxBlock)
{
    auto state = std::make_shared<MixState>();
    state->sampleRate = sampleRate;
    state->maxBlock = maxBlock;
    state->input = Buffer { 2, maxBlock };
    state->points.push_back({ state->input.data(), 2 });
    state->stereo = Buffer { 2, maxBlock };
    return state;
}

// The busses in an order where each comes before those it feeds. The project refuses loops, so every bus finds a place.
std::vector<const Bus*> busOrder(const Project& project)
{
    std::map<std::uint64_t, int> waiting;
    for (const auto& bus : project.busses)
        waiting[bus.id] += 0;
    const auto feeds = [](const Bus& bus) {
        std::vector<std::uint64_t> targets;
        if (bus.strip.output.kind == Kind::bus)
            targets.push_back(bus.strip.output.id);
        for (const auto& send : bus.strip.sends)
            targets.push_back(send.bus);
        return targets;
    };
    for (const auto& bus : project.busses)
        for (const auto target : feeds(bus))
            ++waiting[target];

    std::vector<const Bus*> order;
    std::vector<const Bus*> ready;
    for (const auto& bus : project.busses)
        if (waiting[bus.id] == 0)
            ready.push_back(&bus);
    while (!ready.empty())
    {
        const auto* bus = ready.front();
        ready.erase(ready.begin());
        order.push_back(bus);
        for (const auto target : feeds(*bus))
            if (--waiting[target] == 0)
                if (const auto* next = project.bus(target))
                    ready.push_back(next);
    }
    return order;
}

// An instrument track's regions as notes starting and ending. At the same moment endings come first, so a note played again
// starts again.
std::vector<SequenceEvent> sequenceOf(const Track& track)
{
    std::vector<SequenceEvent> events;
    for (const auto& region : track.regions)
    {
        const auto end = region.start + region.length;
        for (const auto& note : region.notes)
        {
            const auto number = static_cast<std::uint8_t>(std::clamp(note.number, 0, 127));
            const auto at = region.start + note.at;
            events.push_back({ at, number, static_cast<float>(note.velocity), true });
            events.push_back({ std::min(at + note.length, end), number, 0.0f, false });
        }
    }
    std::sort(events.begin(), events.end(), [](const SequenceEvent& a, const SequenceEvent& b) { return a.at != b.at ? a.at < b.at : !a.on && b.on; });
    return events;
}

// A clip's notes as notes starting and ending, from its start. A note that lasts to the clip's end ends where the next time
// round begins, at 0, before the notes that start there; in the first time round nothing is sounding there to end.
std::vector<SequenceEvent> loopOf(const Region& content)
{
    std::vector<SequenceEvent> events;
    for (const auto& note : content.notes)
    {
        const auto number = static_cast<std::uint8_t>(std::clamp(note.number, 0, 127));
        const auto end = std::min(note.at + note.length, content.length);
        events.push_back({ note.at, number, static_cast<float>(note.velocity), true });
        events.push_back({ end == content.length ? 0 : end, number, 0.0f, false });
    }
    std::sort(events.begin(), events.end(), [](const SequenceEvent& a, const SequenceEvent& b) { return a.at != b.at ? a.at < b.at : !a.on && b.on; });
    return events;
}

const ClipPlay* clipIn(const TrackPlan& track, std::uint64_t id)
{
    for (const auto& clip : track.clips)
        if (clip.id == id)
            return &clip;
    return nullptr;
}

// The next multiple of the launch quantize on the time line, at or after `ticks`.
double nextBoundary(double ticks, Ticks quantize)
{
    if (quantize <= 0)
        return ticks;
    const auto step = static_cast<double>(quantize);
    return std::ceil(ticks / step) * step;
}

TrackPlay::What whatOf(std::uint64_t plays)
{
    return plays == playsSong ? TrackPlay::What::song : plays == playsNothing ? TrackPlay::What::stopped : TrackPlay::What::clip;
}

std::string playsText(std::uint64_t plays)
{
    return toText(whatOf(plays), plays);
}

void addScaled(const Buffer& from, Buffer& into, float gain, int samples)
{
    for (int c = 0; c < 2; ++c)
    {
        const auto* source = from.channel(c);
        auto* target = into.channel(c);
        for (int i = 0; i < samples; ++i)
            target[i] += source[i] * gain;
    }
}

// Plays the part of an audio region that falls in a stretch starting at `startSeconds`, adding it into `into` from `offset`.
// Only the stretch's samples from `begin` up to `end` are written: the rest belongs to what the track played before a
// launch, or after it.
void playRegion(const AudioPlay& play, double startSeconds, double deviceRate, Buffer& into, int offset, int samples, int begin, int end)
{
    const auto& data = *play.data;
    const auto step = data.sampleRate / deviceRate; // the recording's frames for each sample played
    const auto first = (startSeconds - play.startSeconds) * data.sampleRate;
    const auto frames = static_cast<double>(play.frames);
    if (first >= frames || first + samples * step <= 0.0)
        return;
    const auto from = std::max(begin, static_cast<int>(std::ceil(-first / step - nudge)));
    const auto to = std::min(end, static_cast<int>(std::ceil((frames - first) / step - nudge)));
    const auto last = static_cast<double>(play.offset + play.frames - 1);
    const auto stereo = data.channels.size() > 1;
    for (int i = from; i < to; ++i)
    {
        const auto at = first + i * step; // frames into the region
        auto fade = play.gain;
        if (play.fadeIn > 0 && at < static_cast<double>(play.fadeIn))
            fade *= static_cast<float>(at / static_cast<double>(play.fadeIn));
        if (play.fadeOut > 0 && at > frames - static_cast<double>(play.fadeOut))
            fade *= static_cast<float>((frames - at) / static_cast<double>(play.fadeOut));
        const auto position = std::clamp(play.reversed ? static_cast<double>(play.offset) + frames - 1.0 - at : static_cast<double>(play.offset) + at,
                                         static_cast<double>(play.offset), last);
        const auto index = static_cast<std::size_t>(position);
        const auto next = std::min(index + 1, static_cast<std::size_t>(last));
        const auto part = static_cast<float>(position - static_cast<double>(index));
        for (int c = 0; c < 2; ++c)
        {
            const auto& channel = data.channels[stereo ? static_cast<std::size_t>(c) : 0];
            into.channel(c)[offset + i] += fade * (channel[index] + (channel[next] - channel[index]) * part);
        }
    }
}

// Sorts notes by when they fall, keeping the order of those at the same sample. In place: nothing is allocated.
void sortByOffset(std::array<Note, 256>& notes, int count)
{
    for (int i = 1; i < count; ++i)
        for (int j = i; j > 0 && notes[static_cast<std::size_t>(j - 1)].offset > notes[static_cast<std::size_t>(j)].offset; --j)
            std::swap(notes[static_cast<std::size_t>(j - 1)], notes[static_cast<std::size_t>(j)]);
}

void addNote(TrackPlan& track, const Note& note)
{
    if (track.noteCount < static_cast<int>(track.notes.size()))
        track.notes[static_cast<std::size_t>(track.noteCount++)] = note;
}

} // namespace

bool Engine::Capture::write(const float* const* inputs, int channels, int frames)
{
    const auto capacity = samples_.size();
    const auto need = static_cast<std::size_t>(channels) * static_cast<std::size_t>(frames);
    const auto at = write_.load(std::memory_order_relaxed);
    if (capacity - (at - read_.load(std::memory_order_acquire)) < need)
        return false;
    for (int f = 0; f < frames; ++f)
        for (int c = 0; c < channels; ++c)
            samples_[(at + static_cast<std::size_t>(f * channels + c)) % capacity] = inputs[c][f];
    write_.store(at + need, std::memory_order_release);
    return true;
}

int Engine::Capture::read(float* into, int frames, int channels)
{
    if (channels <= 0)
        return 0;
    const auto capacity = samples_.size();
    const auto at = read_.load(std::memory_order_relaxed);
    const auto available = static_cast<int>((write_.load(std::memory_order_acquire) - at) / static_cast<std::size_t>(channels));
    const auto count = std::min(frames, available);
    for (std::size_t k = 0; k < static_cast<std::size_t>(count * channels); ++k)
        into[k] = samples_[(at + k) % capacity];
    read_.store(at + static_cast<std::size_t>(count * channels), std::memory_order_release);
    return count;
}

std::string toText(TrackPlay::What what, std::uint64_t clip)
{
    switch (what)
    {
        case TrackPlay::What::song: return "song";
        case TrackPlay::What::stopped: return "stopped";
        case TrackPlay::What::clip: break;
    }
    return cygnus::toText(Ref::clip(clip));
}

Engine::Engine(bool offline) : offline_(offline) {}

Engine::~Engine()
{
    // The audio device has stopped calling process() by now.
    tidy();
    delete next_.exchange(nullptr);
    delete current_;
}

void Engine::prepare(double sampleRate, int maxBlock)
{
    sampleRate_.store(sampleRate);
    maxBlock_.store(std::max(maxBlock, 1));
    needsUpdate_.store(true);
    if (!offline_)
        log::info("engine", "prepared", { { "sample_rate", sampleRate }, { "max_block", static_cast<std::int64_t>(maxBlock) } });
}

std::vector<std::string> Engine::update(const Project& project, const AudioLookup& audio)
{
    needsUpdate_.store(false);
    const auto sampleRate = sampleRate_.load();
    const auto maxBlock = maxBlock_.load();
    std::vector<std::string> problems;

    auto plan = std::make_unique<Plan>();
    plan->sampleRate = sampleRate;
    plan->maxBlock = maxBlock;
    plan->tempos = project.time.tempos;
    plan->meters = project.time.meters;
    plan->launchQuantize = project.launchQuantize;
    launchQuantize_ = project.launchQuantize;

    // Busses, each before those it feeds, keeping the states of those that stay.
    std::map<std::uint64_t, int> busPlace;
    std::map<std::uint64_t, std::shared_ptr<MixState>> busses;
    // A grid is kept while its structure stays, and only its settings move; otherwise it is built again.
    const auto gridState = [&](std::shared_ptr<GridState> kept, const GridLayout& layout, std::vector<Port> points, Ref owner) {
        auto structure = structureOf(layout, points);
        if (kept && kept->sampleRate == sampleRate && kept->maxBlock == maxBlock && kept->structure == structure)
        {
            settle(*kept->grid, layout);
            return kept;
        }
        auto made = std::make_shared<GridState>();
        made->structure = std::move(structure);
        made->sampleRate = sampleRate;
        made->maxBlock = maxBlock;
        std::string problem;
        made->grid = buildGrid(layout, std::move(points), sampleRate, maxBlock, problem);
        if (!problem.empty())
        {
            problems.push_back("The grid of " + toText(owner) + " plays straight through: " + problem);
            if (!offline_)
                log::warn("engine", "grid_refused", { { "owner", toText(owner) }, { "reason", problem } });
        }
        return made;
    };
    const std::vector<Port> stereoIn { { "in", Signal::audio, 2 } };
    std::map<std::uint64_t, std::shared_ptr<GridState>> trackGrids, busGrids;
    for (const auto* bus : busOrder(project))
    {
        auto state = busses_.contains(bus->id) ? busses_[bus->id] : nullptr;
        if (!state || state->sampleRate != sampleRate || state->maxBlock != maxBlock)
            state = makeMixState(sampleRate, maxBlock);
        busses[bus->id] = state;
        auto grid = gridState(busGrids_.contains(bus->id) ? busGrids_[bus->id] : nullptr, bus->grid, stereoIn, Ref::bus(bus->id));
        busGrids[bus->id] = grid;
        busPlace[bus->id] = static_cast<int>(plan->busses.size());
        BusPlan placed;
        placed.id = bus->id;
        placed.state = state;
        placed.grid = grid;
        std::tie(placed.left, placed.right) = balanced(bus->strip.levelDb, bus->strip.pan);
        placed.audible = !bus->strip.mute;
        plan->busses.push_back(std::move(placed));
    }
    const auto routeOf = [&](const Strip& strip, int& output, std::vector<Route>& sends) {
        output = strip.output.kind == Kind::bus && busPlace.contains(strip.output.id) ? busPlace[strip.output.id] : -1;
        for (const auto& send : strip.sends)
            if (busPlace.contains(send.bus))
                sends.push_back({ busPlace[send.bus], gainOf(send.levelDb), send.preFader });
    };
    for (std::size_t i = 0; i < plan->busses.size(); ++i)
        routeOf(project.bus(plan->busses[i].id)->strip, plan->busses[i].output, plan->busses[i].sends);

    // Tracks. A soloed track silences every other that is not.
    const auto anySolo = std::any_of(project.tracks.begin(), project.tracks.end(), [](const Track& track) { return track.strip.solo; });
    std::map<std::uint64_t, std::shared_ptr<TrackState>> tracks;
    for (const auto& track : project.tracks)
    {
        // Kept while its instrument and its outputs stay; its settings alone move on the playing instrument.
        auto state = tracks_.contains(track.id) ? tracks_[track.id] : nullptr;
        auto points = pointsOf(track);
        auto outputs = pointsKey(points);
        if (!state || state->kind != track.kind || state->instrumentId != track.instrument || state->outputs != outputs
            || state->sampleRate != sampleRate || state->maxBlock != maxBlock)
        {
            auto made = makeTrackState(track, sampleRate, maxBlock, std::move(outputs));
            // What the track plays carries over, so the window and the log do not see it go back to the song meanwhile.
            if (state)
            {
                made->shownNow.store(state->shownNow.load());
                made->shownNext.store(state->shownNext.load());
                made->loggedNow = state->loggedNow;
            }
            state = std::move(made);
            if (track.kind == TrackKind::instrument && !track.instrument.empty() && !state->instrument)
            {
                problems.push_back(toText(Ref::track(track.id)) + " asks for the instrument \"" + track.instrument + "\", which does not exist.");
                log::warn("engine", "unknown_instrument", { { "track", toText(Ref::track(track.id)) }, { "instrument", track.instrument } });
            }
        }
        else if (const auto* module = instrumentCalled(track.instrument); module != nullptr && state->instrument)
            for (const auto& setting : module->settings)
                if (!setting.shapesOutputs)
                    state->instrument->set(setting.name, valueOf(*module, track.instrumentSettings, setting.name));
        auto grid = gridState(trackGrids_.contains(track.id) ? trackGrids_[track.id] : nullptr, track.grid, std::move(points), Ref::track(track.id));
        trackGrids[track.id] = grid;
        tracks[track.id] = state;
        TrackPlan placed;
        placed.id = track.id;
        placed.state = state;
        placed.grid = grid;
        std::tie(placed.left, placed.right) = balanced(track.strip.levelDb, track.strip.pan);
        placed.audible = !track.strip.mute && (!anySolo || track.strip.solo);
        routeOf(track.strip, placed.output, placed.sends);
        placed.armed = track.armed;
        placed.monitor = track.monitor;
        placed.input = track.input;
        placed.inputChannels = track.inputChannels;
        if (track.kind == TrackKind::instrument)
            placed.sequence = sequenceOf(track);
        else
            for (const auto& region : track.regions)
            {
                auto data = audio ? audio(region.recording) : nullptr;
                if (!data || data->channels.empty())
                {
                    problems.push_back(toText(Ref::region(region.id)) + " plays " + toText(Ref::recording(region.recording)) + ", whose audio is not loaded.");
                    log::warn("engine", "audio_missing", { { "region", toText(Ref::region(region.id)) }, { "recording", toText(Ref::recording(region.recording)) } });
                    continue;
                }
                const auto frames = framesHeld(*data, region.offset, region.frames);
                if (frames < region.frames)
                    problems.push_back(toText(Ref::region(region.id)) + " plays past the end of the audio loaded for " + toText(Ref::recording(region.recording))
                                       + ", so it stops where the audio does.");
                placed.audio.push_back({ project.time.tempos.secondsAt(region.start), std::move(data), region.offset, frames, region.fadeIn,
                                         region.fadeOut, gainOf(region.gainDb), region.reversed });
            }
        for (const auto& clip : track.clips)
        {
            const auto& content = clip.content;
            ClipPlay play { clip.id, clip.scene, content.length, {}, {}, 0.0 };
            if (track.kind == TrackKind::instrument)
                play.sequence = loopOf(content);
            else
            {
                auto data = audio ? audio(content.recording) : nullptr;
                if (!data || data->channels.empty() || !(data->sampleRate > 0.0))
                {
                    problems.push_back(toText(Ref::clip(clip.id)) + " plays " + toText(Ref::recording(content.recording)) + ", whose audio is not loaded.");
                    log::warn("engine", "audio_missing", { { "clip", toText(Ref::clip(clip.id)) }, { "recording", toText(Ref::recording(content.recording)) } });
                    continue;
                }
                const auto frames = framesHeld(*data, content.offset, content.frames);
                if (frames == 0)
                {
                    problems.push_back(toText(Ref::clip(clip.id)) + " starts past the end of the audio loaded for " + toText(Ref::recording(content.recording)) + ".");
                    continue;
                }
                if (frames < content.frames)
                    problems.push_back(toText(Ref::clip(clip.id)) + " plays past the end of the audio loaded for " + toText(Ref::recording(content.recording))
                                       + ", so it loops where the audio ends.");
                play.seconds = static_cast<double>(frames) / data->sampleRate;
                play.audio = { 0.0, std::move(data), content.offset, frames, content.fadeIn, content.fadeOut, gainOf(content.gainDb), content.reversed };
            }
            placed.clips.push_back(std::move(play));
        }
        plan->tracks.push_back(std::move(placed));
    }

    if (!master_ || master_->sampleRate != sampleRate || master_->maxBlock != maxBlock)
        master_ = makeMixState(sampleRate, maxBlock);
    masterGrid_ = gridState(masterGrid_, project.master.grid, stereoIn, Ref::master());
    plan->master = master_;
    plan->masterGrid = masterGrid_;
    plan->masterGain = gainOf(project.master.levelDb);

    // States of what has gone are dropped here; the plan that still plays them holds them until it is let go of.
    tracks_ = std::move(tracks);
    busses_ = std::move(busses);
    trackGrids_ = std::move(trackGrids);
    busGrids_ = std::move(busGrids);
    // A plan the audio thread has not taken yet is still the message thread's, and can go.
    delete next_.exchange(plan.release(), std::memory_order_acq_rel);
    if (!offline_)
        log::debug("engine", "plan_made", { { "tracks", static_cast<std::int64_t>(project.tracks.size()) }, { "busses", static_cast<std::int64_t>(project.busses.size()) } });
    return problems;
}

void Engine::play() { commands_.push({ Command::Kind::play }); }
void Engine::stop() { commands_.push({ Command::Kind::stop }); }
void Engine::locate(Ticks ticks) { commands_.push({ Command::Kind::locate, static_cast<double>(ticks) }); }
void Engine::setLoop(Ticks from, Ticks to, bool on) { commands_.push({ Command::Kind::loop, static_cast<double>(from), static_cast<double>(to), on }); }
void Engine::setClick(bool on) { commands_.push({ Command::Kind::click, 0.0, 0.0, on }); }
void Engine::setRecording(bool on) { commands_.push({ Command::Kind::record, 0.0, 0.0, on }); }

void Engine::note(std::uint64_t track, int number, float velocity, bool on)
{
    commands_.push({ Command::Kind::note, 0.0, 0.0, on, track, static_cast<std::uint8_t>(std::clamp(number, 0, 127)), std::clamp(velocity, 0.0f, 1.0f) });
}

void Engine::midiNote(std::uint64_t track, int number, float velocity, bool on)
{
    midi_.push({ Command::Kind::note, 0.0, 0.0, on, track, static_cast<std::uint8_t>(std::clamp(number, 0, 127)), std::clamp(velocity, 0.0f, 1.0f) });
}

void Engine::launchClip(std::uint64_t track, std::uint64_t clip)
{
    commands_.push({ Command::Kind::launch, 0.0, 0.0, false, track, 0, 0.0f, clip });
    asked("clip", track, clip, 0);
}

void Engine::launchScene(std::uint64_t scene)
{
    commands_.push({ Command::Kind::scene, 0.0, 0.0, false, 0, 0, 0.0f, scene });
    asked("scene", 0, 0, scene);
}

void Engine::stopClip(std::uint64_t track)
{
    commands_.push({ Command::Kind::launch, 0.0, 0.0, false, track, 0, 0.0f, playsNothing });
    asked("stop", track, 0, 0);
}

void Engine::backToSong(std::uint64_t track)
{
    commands_.push({ Command::Kind::launch, 0.0, 0.0, false, track, 0, 0.0f, playsSong });
    asked("song", track, 0, 0);
}

// The audio thread cannot log, so a launch is logged when it is asked for; what each track then plays is logged by tidy().
void Engine::asked(const char* what, std::uint64_t track, std::uint64_t clip, std::uint64_t scene)
{
    if (offline_)
        return;
    std::vector<log::Field> fields { { "what", std::string { what } }, { "ticks", ticks_.load() }, { "quantize", static_cast<std::int64_t>(launchQuantize_) } };
    if (track != 0)
        fields.push_back({ "track", toText(Ref::track(track)) });
    if (clip != 0)
        fields.push_back({ "clip", toText(Ref::clip(clip)) });
    if (scene != 0)
        fields.push_back({ "scene", toText(Ref::scene(scene)) });
    log::info("live", "launch_asked", std::move(fields));
}

TrackPlay Engine::plays(std::uint64_t track) const
{
    const auto found = tracks_.find(track);
    if (found == tracks_.end())
        return {};
    const auto now = found->second->shownNow.load(std::memory_order_relaxed);
    const auto next = found->second->shownNext.load(std::memory_order_relaxed);
    TrackPlay play;
    play.what = whatOf(now);
    play.clip = play.what == TrackPlay::What::clip ? now : 0;
    play.waiting = next != nothingWaiting;
    if (play.waiting)
    {
        play.next = whatOf(next);
        play.nextClip = play.next == TrackPlay::What::clip ? next : 0;
    }
    return play;
}

void Engine::tidy()
{
    while (const auto plan = retired_.pop())
        delete *plan;

    // What each track plays, in the log when it changes, so an agent can tell a launch happened and when.
    if (!offline_)
        for (auto& [id, state] : tracks_)
            if (const auto now = state->shownNow.load(std::memory_order_relaxed); now != state->loggedNow)
            {
                state->loggedNow = now;
                log::info("live", "track_plays", { { "track", toText(Ref::track(id)) }, { "plays", playsText(now) }, { "ticks", ticks_.load() } });
            }
}

std::vector<RecordEvent> Engine::recordEvents()
{
    std::vector<RecordEvent> events;
    while (const auto event = recordEvents_.pop())
        events.push_back(*event);
    return events;
}

std::vector<RecordedNote> Engine::recordedNotes()
{
    std::vector<RecordedNote> notes;
    while (const auto note = recordedNotes_.pop())
        notes.push_back(*note);
    return notes;
}

int Engine::readCapture(float* into, int frames, int channels)
{
    return capture_.read(into, frames, channels);
}

Readout Engine::readout() const
{
    return { playing_.load(), recording_.load(), ticks_.load(), load_.load(), peakLoad_.load(), overloads_.load(), blocks_.load(), overruns_.load(),
             sampleRate_.load(), maxBlock_.load() };
}

void Engine::handle(const Command& command)
{
    switch (command.kind)
    {
        case Command::Kind::play: startPlaying(); break;
        case Command::Kind::stop:
            // A launch still waiting happens now; launched clips start again from their starts when play does.
            if (transport_.playing() && current_ != nullptr)
                for (auto& track : current_->tracks)
                    if (auto& live = track.state->live; live.next != nothingWaiting)
                    {
                        live.now = std::exchange(live.next, nothingWaiting);
                        live.origin = transport_.position();
                    }
            transport_.stop();
            recordWanted_ = false; // stopping ends a take
            break;
        case Command::Kind::locate: transport_.locate(command.from); break;
        case Command::Kind::loop: transport_.setLoop(command.from, command.to, command.on); break;
        case Command::Kind::click: click_.on = command.on; break;
        case Command::Kind::record:
            recordWanted_ = command.on;
            if (command.on)
                startPlaying();
            break;
        case Command::Kind::launch:
            if (current_ != nullptr)
                for (auto& track : current_->tracks)
                    if (command.track == 0 || track.id == command.track)
                        ask(track, command.target);
            break;
        case Command::Kind::scene:
            if (current_ != nullptr)
                for (auto& track : current_->tracks)
                    for (const auto& clip : track.clips)
                        if (clip.scene == command.target)
                            ask(track, clip.id);
            break;
        case Command::Kind::note:
            if (current_ != nullptr)
                for (auto& track : current_->tracks)
                    if (track.id == command.track)
                    {
                        addNote(track, { 0, command.number, command.velocity, command.on });
                        // Played while recording on an armed track, the note is kept, where it was played.
                        if (track.armed && recordWanted_ && transport_.playing())
                            recordedNotes_.push({ track.id, transport_.position(), command.number, command.velocity, command.on });
                    }
            break;
    }
}

void Engine::startPlaying()
{
    if (transport_.playing())
        return;
    transport_.play();
    startedNow_ = true;
    // Launched clips start again from their starts, where play starts.
    if (current_ != nullptr)
        for (auto& track : current_->tracks)
            track.state->live.origin = transport_.position();
}

// A track asked to play a clip, the song (playsSong) or nothing (playsNothing): at the next boundary of the launch
// quantize while playing; at once while stopped, when a launch also starts the transport.
void Engine::ask(TrackPlan& track, std::uint64_t next)
{
    auto& live = track.state->live;
    const auto launches = next != playsSong && next != playsNothing;
    if (launches && clipIn(track, next) == nullptr)
        return;
    if (launches)
        startPlaying();
    if (!transport_.playing())
    {
        live.now = next;
        live.next = nothingWaiting;
        return;
    }
    live.next = next;
    live.at = startedNow_ ? atOnce : nextBoundary(transport_.position(), current_->launchQuantize);
}

void Engine::startOrStopTake(int inputChannels)
{
    const auto capturing = recordWanted_ && transport_.playing();
    if (capturing && !takeOpen_)
    {
        takeOpen_ = true;
        takeChannels_ = std::clamp(inputChannels, 0, captureChannels);
        recordEvents_.push({ true, transport_.position(), captured_, takeChannels_ });
    }
    else if (!capturing && takeOpen_)
    {
        takeOpen_ = false;
        // Stopping moves the playhead back, so the take ends where the last block did.
        recordEvents_.push({ false, lastTicks_ >= 0.0 ? lastTicks_ : transport_.position(), captured_, takeChannels_ });
    }
}

void Engine::process(const float* const* inputs, int inputChannels, float* const* outputs, int outputChannels, int samples)
{
    const NoDenormals noDenormals;
    const auto started = std::chrono::steady_clock::now();
    if (inputs == nullptr)
        inputChannels = 0;

    // A new plan, if one waits and the one playing can be handed back.
    if (next_.load(std::memory_order_acquire) != nullptr && !retired_.full())
        if (auto* incoming = next_.exchange(nullptr, std::memory_order_acq_rel))
        {
            for (auto& track : incoming->tracks)
            {
                // A track given a new state, such as for a new instrument, plays on what it played.
                if (current_ != nullptr)
                    for (const auto& before : current_->tracks)
                        if (before.id == track.id && before.state != track.state)
                            track.state->live = before.state->live;
                // A clip that has gone from the project stops waiting, or sends its track back to the song.
                auto& live = track.state->live;
                if (live.next != nothingWaiting && whatOf(live.next) == TrackPlay::What::clip && clipIn(track, live.next) == nullptr)
                    live.next = nothingWaiting;
                if (whatOf(live.now) == TrackPlay::What::clip && clipIn(track, live.now) == nullptr && live.next == nothingWaiting)
                {
                    live.next = playsSong;
                    live.at = atOnce;
                    if (!transport_.playing())
                        live.now = std::exchange(live.next, nothingWaiting);
                }
                // A note sounding now that what the track plays no longer ends, because it was taken out mid-note, ends here:
                // otherwise it would sound until the music stops.
                const auto* clip = live.now == playsSong || live.now == playsNothing ? nullptr : clipIn(track, live.now);
                const auto& sequence = clip != nullptr ? clip->sequence : track.sequence;
                for (std::size_t number = 0; number < track.state->sounding.size(); ++number)
                    if (track.state->sounding[number]
                        && (live.now == playsNothing
                            || std::none_of(sequence.begin(), sequence.end(), [&](const SequenceEvent& event) { return !event.on && event.number == number; })))
                    {
                        track.state->sounding[number] = false;
                        addNote(track, { 0, static_cast<std::uint8_t>(number), 0.0f, false });
                    }
            }
            if (current_ != nullptr)
                retired_.push(current_);
            current_ = incoming;
            transport_.setSampleRate(current_->sampleRate);
        }

    startedNow_ = false;
    while (const auto command = commands_.pop())
        handle(*command);
    while (const auto command = midi_.pop())
        handle(*command);
    startOrStopTake(inputChannels);

    // The input, as it is, into the take.
    if (takeOpen_ && takeChannels_ > 0)
    {
        if (capture_.write(inputs, takeChannels_, samples))
            captured_ += samples;
        else
            overruns_.fetch_add(1, std::memory_order_relaxed);
    }

    const auto sampleRate = sampleRate_.load(std::memory_order_relaxed);
    if (current_ == nullptr || current_->sampleRate != sampleRate)
    {
        // Until a plan made for this device arrives, silence.
        for (int c = 0; c < outputChannels; ++c)
            std::fill_n(outputs[c], samples, 0.0f);
    }
    else
        for (int offset = 0; offset < samples; offset += current_->maxBlock)
            render(inputs, inputChannels, outputs, outputChannels, offset, std::min(current_->maxBlock, samples - offset));

    if (current_ != nullptr)
        for (auto& track : current_->tracks)
        {
            track.state->shownNow.store(track.state->live.now, std::memory_order_relaxed);
            track.state->shownNext.store(track.state->live.next, std::memory_order_relaxed);
        }
    playing_.store(transport_.playing(), std::memory_order_relaxed);
    recording_.store(takeOpen_ || recordWanted_, std::memory_order_relaxed);
    ticks_.store(transport_.position(), std::memory_order_relaxed);
    const auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    const auto load = static_cast<float>(took * sampleRate / std::max(samples, 1));
    load_.store(load, std::memory_order_relaxed);
    if (load > peakLoad_.load(std::memory_order_relaxed))
        peakLoad_.store(load, std::memory_order_relaxed);
    if (load >= 1.0f)
        overloads_.fetch_add(1, std::memory_order_relaxed);
    blocks_.fetch_add(1, std::memory_order_relaxed);
}

void Engine::render(const float* const* inputs, int inputChannels, float* const* outputs, int outputChannels, int offset, int samples)
{
    auto& plan = *current_;
    std::array<Stretch, 16> stretches {};
    const auto stretchCount = transport_.advance(samples, plan.tempos, stretches);

    // Notes a track's regions or clips started end when the music stops, when what the track plays changes, and when the
    // music jumps (a loop, a new position) on a track playing the song: a clip plays on in its own time.
    const auto release = [&](TrackPlan& track, int at) {
        for (std::size_t number = 0; number < track.state->sounding.size(); ++number)
            if (std::exchange(track.state->sounding[number], false))
                addNote(track, { at, static_cast<std::uint8_t>(number), 0.0f, false });
    };
    if (stretchCount == 0 && wasPlaying_)
        for (auto& track : plan.tracks)
            release(track, 0);

    // Audio tracks start each block empty; their regions or clips add into them, stretch by stretch.
    for (auto& track : plan.tracks)
        if (!track.state->instrument)
            track.state->source.clear(samples);

    // What each track plays, notes on the samples where they fall; the click on every beat, the first of each bar higher.
    std::array<std::pair<int, bool>, 32> clicks {};
    std::size_t clickCount = 0;
    for (std::size_t s = 0; s < stretchCount; ++s)
    {
        const auto& stretch = stretches[s];
        const auto jumped = lastTicks_ >= 0.0 && std::abs(stretch.from - lastTicks_) > 1e-6;
        const auto perSample = (stretch.to - stretch.from) / stretch.samples;
        // A note belongs to the stretch whose samples it lands on, so the stretch takes those from `edge` before its start
        // to `edge` before its end.
        const auto edge = nudge * perSample;
        const auto sampleOf = [&](double ticks) {
            return std::clamp(stretch.offset + static_cast<int>(std::floor((ticks - stretch.from) / perSample + nudge)), 0, samples - 1);
        };
        // The stretch's own samples, from 0, up to where the time line reaches `ticks`.
        const auto indexOf = [&](double ticks) {
            return ticks >= stretch.to ? stretch.samples : std::clamp(static_cast<int>(std::floor((ticks - stretch.from) / perSample + nudge)), 0, stretch.samples);
        };
        const auto startSeconds = secondsAt(plan.tempos, stretch.from);

        // The notes or audio a track plays from `from` to `to` on the time line, inside this stretch.
        const auto playPart = [&](TrackPlan& track, double from, double to) {
            const auto& live = track.state->live;
            if (to <= from || live.now == playsNothing)
                return;
            const auto* clip = live.now == playsSong ? nullptr : clipIn(track, live.now);
            if (live.now != playsSong && clip == nullptr)
                return;
            const auto note = [&](const SequenceEvent& event, double at) {
                auto& sounding = track.state->sounding[event.number];
                if (!event.on && !sounding)
                    return;
                sounding = event.on;
                addNote(track, { sampleOf(at), event.number, event.velocity, event.on });
            };
            const auto begin = indexOf(from), end = indexOf(to);
            const auto low = from - edge, high = to - edge; // the notes that land here

            if (clip == nullptr && track.state->kind == TrackKind::instrument)
            {
                const auto first = std::lower_bound(track.sequence.begin(), track.sequence.end(), low,
                                                    [](const SequenceEvent& event, double at) { return static_cast<double>(event.at) < at; });
                for (auto event = first; event != track.sequence.end() && static_cast<double>(event->at) < high; ++event)
                    note(*event, static_cast<double>(event->at));
            }
            else if (clip == nullptr)
            {
                for (const auto& play : track.audio)
                    playRegion(play, startSeconds, plan.sampleRate, track.state->source, stretch.offset, stretch.samples, begin, end);
            }
            else if (track.state->kind == TrackKind::instrument)
            {
                // Each time round the loop, from where it begins on the time line: whole ticks, so its notes land on the
                // same samples a region's would.
                const auto length = static_cast<double>(clip->length);
                const auto into = std::max(0.0, low - live.origin), until = high - live.origin;
                for (auto lap = std::floor(into / length); lap * length < until; lap += 1.0)
                {
                    const auto starts = live.origin + lap * length;
                    const auto lapLow = std::max(0.0, into - lap * length), lapHigh = std::min(length, until - lap * length);
                    const auto first = std::lower_bound(clip->sequence.begin(), clip->sequence.end(), lapLow,
                                                        [](const SequenceEvent& event, double at) { return static_cast<double>(event.at) < at; });
                    for (auto event = first; event != clip->sequence.end() && static_cast<double>(event->at) < lapHigh; ++event)
                        note(*event, starts + static_cast<double>(event->at));
                }
            }
            else
            {
                // An audio clip loops by its length in time, whatever the tempo.
                const auto into = startSeconds - secondsAt(plan.tempos, live.origin); // seconds into the clip where the stretch starts
                const auto since = std::max(0.0, into + begin / plan.sampleRate), until = into + end / plan.sampleRate;
                for (auto lap = std::floor(since / clip->seconds); lap * clip->seconds < until; lap += 1.0)
                    playRegion(clip->audio, into - lap * clip->seconds, plan.sampleRate, track.state->source, stretch.offset, stretch.samples, begin, end);
            }
        };

        for (auto& track : plan.tracks)
        {
            auto& live = track.state->live;
            if (jumped)
            {
                if (live.now == playsSong)
                    release(track, stretch.offset);
                live.origin += stretch.from - lastTicks_;
                if (live.next != nothingWaiting)
                    live.at = atOnce; // a launch waiting happens at the jump, so a loop shorter than the quantize cannot hold it back
            }
            auto from = stretch.from;
            if (live.next != nothingWaiting && live.at < stretch.to - edge)
            {
                // A launch: what the track played until its moment, its notes ended there, then what it plays now. A
                // moment on the bar stays exactly there, so the clip's notes land where a region's on that bar would.
                const auto at = live.at < stretch.from - edge ? stretch.from : live.at;
                playPart(track, from, at);
                release(track, sampleOf(at));
                live.now = std::exchange(live.next, nothingWaiting);
                live.origin = at;
                from = at;
            }
            playPart(track, from, stretch.to);
        }
        lastTicks_ = stretch.to;

        if (click_.on)
        {
            const auto firstTick = static_cast<Ticks>(std::ceil(stretch.from));
            const auto at = plan.meters.position(firstTick);
            auto beat = at.tick == 0 ? firstTick : plan.meters.ticksAt({ at.bar, at.beat, 0 }) + plan.meters.at(at.bar).beatLength();
            while (static_cast<double>(beat) < stretch.to && clickCount < clicks.size())
            {
                const auto where = plan.meters.position(beat);
                clicks[clickCount++] = { sampleOf(static_cast<double>(beat)), where.beat == 0 };
                beat += plan.meters.at(where.bar).beatLength();
            }
        }
    }
    if (stretchCount == 0)
        lastTicks_ = -1.0;
    wasPlaying_ = stretchCount > 0;

    // Busses and the master start each block empty; tracks add into them.
    for (auto& bus : plan.busses)
        bus.state->input.clear(samples);
    plan.master->input.clear(samples);
    const auto destination = [&](int bus) -> Buffer& { return bus < 0 ? plan.master->input : plan.busses[static_cast<std::size_t>(bus)].state->input; };

    // A strip's sound: pre-fader sends, the fader (moved smoothly over the block), its output, post-fader sends.
    const auto strip = [&](Buffer& sound, float& lastLeft, float& lastRight, float left, float right, bool audible, int output, const std::vector<Route>& sends) {
        if (audible)
            for (const auto& send : sends)
                if (send.preFader)
                    addScaled(sound, destination(send.bus), send.gain, samples);
        const auto toLeft = audible ? left : 0.0f, toRight = audible ? right : 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            const auto moved = static_cast<float>(i + 1) / static_cast<float>(samples);
            sound.channel(0)[i] *= lastLeft + (toLeft - lastLeft) * moved;
            sound.channel(1)[i] *= lastRight + (toRight - lastRight) * moved;
        }
        lastLeft = toLeft;
        lastRight = toRight;
        addScaled(sound, destination(output), 1.0f, samples);
        if (audible)
            for (const auto& send : sends)
                if (!send.preFader)
                    addScaled(sound, destination(send.bus), send.gain, samples);
    };

    for (auto& track : plan.tracks)
    {
        auto& state = *track.state;
        if (state.instrument)
        {
            sortByOffset(track.notes, track.noteCount);
            state.instrument->render({ track.notes.data(), static_cast<std::size_t>(track.noteCount) }, state.source.data(), samples);
        }
        else
        {
            // Its regions or clips are in its source already. An armed audio track that monitors plays its input, mono to
            // both sides.
            if (track.armed && track.monitor && state.kind == TrackKind::audio)
                for (int c = 0; c < 2; ++c)
                {
                    const auto channel = track.input + (track.inputChannels == 2 ? c : 0);
                    if (channel < inputChannels)
                        for (int i = 0; i < samples; ++i)
                            state.source.channel(c)[i] += inputs[channel][offset + i];
                }
        }
        track.noteCount = 0;
        track.grid->grid->process(state.points, { state.stereo.data(), 2 }, samples);
        strip(state.stereo, state.lastLeft, state.lastRight, track.left, track.right, track.audible, track.output, track.sends);
    }
    for (auto& bus : plan.busses)
    {
        auto& state = *bus.state;
        bus.grid->grid->process(state.points, { state.stereo.data(), 2 }, samples);
        strip(state.stereo, state.lastLeft, state.lastRight, bus.left, bus.right, bus.audible, bus.output, bus.sends);
    }

    auto& master = *plan.master;
    plan.masterGrid->grid->process(master.points, { master.stereo.data(), 2 }, samples);
    for (int i = 0; i < samples; ++i)
    {
        const auto moved = static_cast<float>(i + 1) / static_cast<float>(samples);
        const auto gain = master.lastLeft + (plan.masterGain - master.lastLeft) * moved;
        master.stereo.channel(0)[i] *= gain;
        master.stereo.channel(1)[i] *= gain;
    }
    master.lastLeft = plan.masterGain;

    // The click, beside the music rather than through the master's fader.
    std::size_t nextClick = 0;
    const auto rate = static_cast<float>(plan.sampleRate);
    for (int i = 0; i < samples; ++i)
    {
        while (nextClick < clickCount && clicks[nextClick].first == i)
        {
            const auto accent = clicks[nextClick++].second;
            click_.length = static_cast<int>(0.03f * rate);
            click_.left = click_.length;
            click_.phase = 0.0f;
            click_.step = (accent ? 1500.0f : 1000.0f) / rate;
            click_.level = accent ? 0.35f : 0.22f;
        }
        if (click_.left > 0)
        {
            const auto envelope = static_cast<float>(click_.left--) / static_cast<float>(click_.length);
            const auto sample = click_.level * envelope * envelope * std::sin(2.0f * std::numbers::pi_v<float> * click_.phase);
            click_.phase += click_.step;
            master.stereo.channel(0)[i] += sample;
            master.stereo.channel(1)[i] += sample;
        }
    }

    for (int c = 0; c < outputChannels; ++c)
    {
        auto* out = outputs[c] + offset;
        if (outputChannels == 1)
            for (int i = 0; i < samples; ++i)
                out[i] = 0.5f * (master.stereo.channel(0)[i] + master.stereo.channel(1)[i]);
        else if (c < 2)
            std::copy_n(master.stereo.channel(c), samples, out);
        else
            std::fill_n(out, samples, 0.0f);
    }
}

std::vector<Span> soundingSpans(const Project& project, std::uint64_t track, double tailSeconds)
{
    const auto* found = project.track(track);
    if (found == nullptr)
        return {};
    std::vector<Span> spans;
    for (const auto& region : found->regions)
        spans.push_back({ region.start, project.endOf(*found, region) });
    std::sort(spans.begin(), spans.end(), [](const Span& a, const Span& b) { return a.from < b.from; });

    std::vector<Span> joined;
    const auto& tempos = project.time.tempos;
    for (const auto& span : spans)
    {
        if (!joined.empty() && tempos.secondsAt(span.from) <= tempos.secondsAt(joined.back().to) + tailSeconds)
            joined.back().to = std::max(joined.back().to, span.to);
        else
            joined.push_back(span);
    }
    return joined;
}

AudioData renderTrack(const Project& project, const AudioLookup& audio, std::uint64_t track, Ticks from, double seconds, double sampleRate)
{
    // The track alone: soloed, nothing armed.
    auto alone = project;
    for (auto& other : alone.tracks)
    {
        other.strip.solo = other.id == track;
        other.armed = false;
    }
    constexpr int block = 512;
    Engine engine { true };
    engine.prepare(sampleRate, block);
    engine.update(alone, audio);
    engine.locate(from);
    engine.play();

    AudioData out;
    out.sampleRate = sampleRate;
    const auto total = static_cast<std::size_t>(std::ceil(std::max(seconds, 0.0) * sampleRate));
    out.channels.assign(2, std::vector<float>(total));
    for (std::size_t at = 0; at < total; at += block)
    {
        float* channels[2] = { out.channels[0].data() + at, out.channels[1].data() + at };
        engine.process(nullptr, 0, channels, 2, static_cast<int>(std::min<std::size_t>(block, total - at)));
        engine.tidy();
    }
    return out;
}

} // namespace cygnus::engine
