#include "engine/Engine.h"

#include "core/Log.h"
#include "engine/Buffer.h"
#include "engine/Grid.h"
#include "engine/Instrument.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>

namespace cygnus::engine {

// A track's instrument and grid, and what its fader last was: what outlasts a plan.
struct TrackState
{
    std::string instrumentId;
    double sampleRate = 0.0;
    int maxBlock = 0;
    std::unique_ptr<Instrument> instrument;
    Buffer instrumentOut;         // every channel of every output of the instrument
    std::vector<Channels> points; // one for each output, into instrumentOut
    std::unique_ptr<Grid> grid;
    Buffer stereo;
    float lastLeft = 0.0f, lastRight = 0.0f;
};

// A bus or the master: a stereo input, its grid, and what its fader last was.
struct MixState
{
    double sampleRate = 0.0;
    int maxBlock = 0;
    Buffer input;
    std::vector<Channels> points;
    std::unique_ptr<Grid> grid;
    Buffer stereo;
    float lastLeft = 0.0f, lastRight = 0.0f;
};

// Where a strip's sound goes: a bus, by its place in the plan, or the master (-1).
struct Route
{
    int bus = -1;
    float gain = 1.0f;
    bool preFader = false;
};

struct TrackPlan
{
    std::uint64_t id = 0;
    std::shared_ptr<TrackState> state;
    float left = 1.0f, right = 1.0f;
    bool audible = true;
    int output = -1;
    std::vector<Route> sends;
    std::array<Note, 256> notes {};
    int noteCount = 0;
};

struct BusPlan
{
    std::uint64_t id = 0;
    std::shared_ptr<MixState> state;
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
    float masterGain = 1.0f;
    TempoMap tempos;
    MeterMap meters;
};

namespace {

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

std::shared_ptr<TrackState> makeTrackState(const std::string& instrumentId, double sampleRate, int maxBlock)
{
    auto state = std::make_shared<TrackState>();
    state->instrumentId = instrumentId;
    state->sampleRate = sampleRate;
    state->maxBlock = maxBlock;
    state->instrument = makeInstrument(instrumentId);

    std::vector<Port> points;
    if (state->instrument)
    {
        state->instrument->prepare(sampleRate, maxBlock);
        state->instrumentOut = Buffer { state->instrument->channelCount(), maxBlock };
        int at = 0;
        for (const auto& output : state->instrument->outputs())
        {
            points.push_back({ output.name, Signal::audio, output.channels });
            state->points.push_back({ state->instrumentOut.data() + at, output.channels });
            at += output.channels;
        }
    }
    const auto count = static_cast<int>(points.size());
    state->grid = std::get<std::unique_ptr<Grid>>(Grid::build(GridSpec::through(count), std::move(points), sampleRate, maxBlock));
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
    state->grid = std::get<std::unique_ptr<Grid>>(Grid::build(GridSpec::through(1), { { "in", Signal::audio, 2 } }, sampleRate, maxBlock));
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

} // namespace

Engine::Engine() = default;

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
    log::info("engine", "prepared", { { "sample_rate", sampleRate }, { "max_block", static_cast<std::int64_t>(maxBlock) } });
}

std::vector<std::string> Engine::update(const Project& project)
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

    // Busses, each before those it feeds, keeping the states of those that stay.
    std::map<std::uint64_t, int> busPlace;
    std::map<std::uint64_t, std::shared_ptr<MixState>> busses;
    for (const auto* bus : busOrder(project))
    {
        auto state = busses_.contains(bus->id) ? busses_[bus->id] : nullptr;
        if (!state || state->sampleRate != sampleRate || state->maxBlock != maxBlock)
            state = makeMixState(sampleRate, maxBlock);
        busses[bus->id] = state;
        busPlace[bus->id] = static_cast<int>(plan->busses.size());
        BusPlan placed;
        placed.id = bus->id;
        placed.state = state;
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
        auto state = tracks_.contains(track.id) ? tracks_[track.id] : nullptr;
        if (!state || state->instrumentId != track.instrument || state->sampleRate != sampleRate || state->maxBlock != maxBlock)
        {
            state = makeTrackState(track.instrument, sampleRate, maxBlock);
            if (!track.instrument.empty() && !state->instrument)
            {
                problems.push_back(toText(Ref::track(track.id)) + " asks for the instrument \"" + track.instrument + "\", which does not exist.");
                log::warn("engine", "unknown_instrument", { { "track", toText(Ref::track(track.id)) }, { "instrument", track.instrument } });
            }
        }
        tracks[track.id] = state;
        TrackPlan placed;
        placed.id = track.id;
        placed.state = state;
        std::tie(placed.left, placed.right) = balanced(track.strip.levelDb, track.strip.pan);
        placed.audible = !track.strip.mute && (!anySolo || track.strip.solo);
        routeOf(track.strip, placed.output, placed.sends);
        plan->tracks.push_back(std::move(placed));
    }

    if (!master_ || master_->sampleRate != sampleRate || master_->maxBlock != maxBlock)
        master_ = makeMixState(sampleRate, maxBlock);
    plan->master = master_;
    plan->masterGain = gainOf(project.master.levelDb);

    // States of what has gone are dropped here; the plan that still plays them holds them until it is let go of.
    tracks_ = std::move(tracks);
    busses_ = std::move(busses);
    // A plan the audio thread has not taken yet is still the message thread's, and can go.
    delete next_.exchange(plan.release(), std::memory_order_acq_rel);
    log::debug("engine", "plan_made", { { "tracks", static_cast<std::int64_t>(project.tracks.size()) }, { "busses", static_cast<std::int64_t>(project.busses.size()) } });
    return problems;
}

void Engine::play()
{
    commands_.push({ Command::Kind::play });
}

void Engine::stop()
{
    commands_.push({ Command::Kind::stop });
}

void Engine::locate(Ticks ticks)
{
    commands_.push({ Command::Kind::locate, static_cast<double>(ticks) });
}

void Engine::setLoop(Ticks from, Ticks to, bool on)
{
    commands_.push({ Command::Kind::loop, static_cast<double>(from), static_cast<double>(to), on });
}

void Engine::setClick(bool on)
{
    commands_.push({ Command::Kind::click, 0.0, 0.0, on });
}

void Engine::note(std::uint64_t track, int number, float velocity, bool on)
{
    commands_.push({ Command::Kind::note, 0.0, 0.0, on, track, static_cast<std::uint8_t>(std::clamp(number, 0, 127)), std::clamp(velocity, 0.0f, 1.0f) });
}

void Engine::midiNote(std::uint64_t track, int number, float velocity, bool on)
{
    midi_.push({ Command::Kind::note, 0.0, 0.0, on, track, static_cast<std::uint8_t>(std::clamp(number, 0, 127)), std::clamp(velocity, 0.0f, 1.0f) });
}

void Engine::tidy()
{
    while (const auto plan = retired_.pop())
        delete *plan;
}

Readout Engine::readout() const
{
    return { playing_.load(), ticks_.load(), load_.load(), peakLoad_.load(), overloads_.load(), blocks_.load(), sampleRate_.load(), maxBlock_.load() };
}

void Engine::handle(const Command& command)
{
    switch (command.kind)
    {
        case Command::Kind::play: transport_.play(); break;
        case Command::Kind::stop: transport_.stop(); break;
        case Command::Kind::locate: transport_.locate(command.from); break;
        case Command::Kind::loop: transport_.setLoop(command.from, command.to, command.on); break;
        case Command::Kind::click: click_.on = command.on; break;
        case Command::Kind::note:
            if (current_ != nullptr)
                for (auto& track : current_->tracks)
                    if (track.id == command.track && track.noteCount < static_cast<int>(track.notes.size()))
                        track.notes[static_cast<std::size_t>(track.noteCount++)] = { 0, command.number, command.velocity, command.on };
            break;
    }
}

void Engine::process(float* const* outputs, int channels, int samples)
{
    const auto started = std::chrono::steady_clock::now();

    // A new plan, if one waits and the one playing can be handed back.
    if (next_.load(std::memory_order_acquire) != nullptr && !retired_.full())
        if (auto* incoming = next_.exchange(nullptr, std::memory_order_acq_rel))
        {
            if (current_ != nullptr)
                retired_.push(current_);
            current_ = incoming;
            transport_.setSampleRate(current_->sampleRate);
        }

    while (const auto command = commands_.pop())
        handle(*command);
    while (const auto command = midi_.pop())
        handle(*command);

    const auto sampleRate = sampleRate_.load(std::memory_order_relaxed);
    if (current_ == nullptr || current_->sampleRate != sampleRate)
    {
        // Until a plan made for this device arrives, silence.
        for (int c = 0; c < channels; ++c)
            std::fill_n(outputs[c], samples, 0.0f);
    }
    else
        for (int offset = 0; offset < samples; offset += current_->maxBlock)
            render(outputs, channels, offset, std::min(current_->maxBlock, samples - offset));

    playing_.store(transport_.playing(), std::memory_order_relaxed);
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

void Engine::render(float* const* outputs, int channels, int offset, int samples)
{
    auto& plan = *current_;

    // Time moves on; the click ticks with it, on every beat, the first of each bar higher.
    std::array<Stretch, 16> stretches {};
    const auto stretchCount = transport_.advance(samples, plan.tempos, stretches);
    std::array<std::pair<int, bool>, 32> clicks {};
    std::size_t clickCount = 0;
    if (click_.on)
        for (std::size_t s = 0; s < stretchCount; ++s)
        {
            const auto& stretch = stretches[s];
            const auto perSample = (stretch.to - stretch.from) / stretch.samples;
            const auto first = static_cast<Ticks>(std::ceil(stretch.from));
            const auto at = plan.meters.position(first);
            auto beat = at.tick == 0 ? first : plan.meters.ticksAt({ at.bar, at.beat, 0 }) + plan.meters.at(at.bar).beatLength();
            while (static_cast<double>(beat) < stretch.to && clickCount < clicks.size())
            {
                const auto where = plan.meters.position(beat);
                const auto sample = stretch.offset + static_cast<int>((static_cast<double>(beat) - stretch.from) / perSample);
                clicks[clickCount++] = { std::min(sample, samples - 1), where.beat == 0 };
                beat += plan.meters.at(where.bar).beatLength();
            }
        }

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
            state.instrument->render({ track.notes.data(), static_cast<std::size_t>(track.noteCount) }, state.instrumentOut.data(), samples);
        track.noteCount = 0;
        state.grid->process(state.points, { state.stereo.data(), 2 }, samples);
        strip(state.stereo, state.lastLeft, state.lastRight, track.left, track.right, track.audible, track.output, track.sends);
    }
    for (auto& bus : plan.busses)
    {
        auto& state = *bus.state;
        state.grid->process(state.points, { state.stereo.data(), 2 }, samples);
        strip(state.stereo, state.lastLeft, state.lastRight, bus.left, bus.right, bus.audible, bus.output, bus.sends);
    }

    auto& master = *plan.master;
    master.grid->process(master.points, { master.stereo.data(), 2 }, samples);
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
    const auto sampleRate = static_cast<float>(plan.sampleRate);
    for (int i = 0; i < samples; ++i)
    {
        if (nextClick < clickCount && clicks[nextClick].first == i)
        {
            const auto accent = clicks[nextClick++].second;
            click_.length = static_cast<int>(0.03f * sampleRate);
            click_.left = click_.length;
            click_.phase = 0.0f;
            click_.step = (accent ? 1500.0f : 1000.0f) / sampleRate;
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

    for (int c = 0; c < channels; ++c)
    {
        auto* out = outputs[c] + offset;
        if (channels == 1)
            for (int i = 0; i < samples; ++i)
                out[i] = 0.5f * (master.stereo.channel(0)[i] + master.stereo.channel(1)[i]);
        else if (c < 2)
            std::copy_n(master.stereo.channel(c), samples, out);
        else
            std::fill_n(out, samples, 0.0f);
    }
}

} // namespace cygnus::engine
