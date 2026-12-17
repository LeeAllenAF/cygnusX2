#include "app/Studio.h"

#include "core/Clips.h"
#include "core/Log.h"

#include <algorithm>
#include <cmath>

namespace cygnus {

namespace {

constexpr int timerHz = 20;
constexpr int metricsEvery = 10 * timerHz; // every ten seconds
constexpr double bounceTail = 2.0;         // seconds after the last region, for releases and echoes

const Author person = Author::person();

// The first track that matches, or 0.
template <typename Matches>
std::uint64_t firstTrack(const Project& project, Matches&& matches)
{
    const auto found = std::find_if(project.tracks.begin(), project.tracks.end(), matches);
    return found == project.tracks.end() ? 0 : found->id;
}

// A short figure for the synth to play, so there is something on the song's lane to hear and to bounce.
Region demoRegion()
{
    Region region;
    region.name = "Figure";
    region.length = 2 * 4 * ticksPerQuarter; // two bars of 4/4
    const int figure[] = { 60, 64, 67, 72, 67, 64, 60, 55 };
    for (int i = 0; i < 8; ++i)
        region.notes.push_back({ i * ticksPerQuarter, ticksPerQuarter / 2, figure[i], 0.8 });
    return region;
}

// Another figure, for the synth's clip in scene 1: launched, it takes the synth over from the song's figure.
Region demoClip()
{
    Region content;
    content.name = "Riff";
    content.length = 2 * 4 * ticksPerQuarter; // two bars of 4/4
    const int riff[] = { 57, 60, 64, 69, 72, 69, 64, 60 };
    for (int i = 0; i < 8; ++i)
        content.notes.push_back({ i * ticksPerQuarter, ticksPerQuarter / 2, riff[i], 0.8 });
    return content;
}

// When a launch asked for now happens, in a few words.
juce::String whenLaunched(const Project& project, bool playing)
{
    if (!playing || project.launchQuantize == 0)
        return "now";
    return project.launchQuantize == 4 * ticksPerQuarter ? "at the next bar" : "at the next launch point";
}

} // namespace

Studio::Studio(bool withDevices, juce::File folder) : folder_(std::move(folder))
{
    // Music, not Documents: Windows may move Documents into a OneDrive that syncs while a take is being written, and on the
    // first rig it was an employer's.
    if (withDevices && folder_ == juce::File {})
        folder_ = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("CygnusX2").getChildFile("Projects").getChildFile("Untitled");
    if (folder_ != juce::File {})
    {
        if (folder_.getChildFile("project.json").existsAsFile())
        {
            auto opened = files::open(folder_);
            if (auto* loaded = std::get_if<files::Opened>(&opened))
            {
                project_ = std::move(loaded->project);
                if (loaded->replayed > 0)
                    say(juce::String(loaded->replayed) + " changes made before the app last stopped came back from the journal.");
            }
            else
                say("The project could not be opened: " + juce::String(std::get<Error>(opened).message) + " A new one was started.");
        }
        journal_ = std::make_unique<files::Journal>(folder_);
        loadAudio();
    }

    history_.listen([this](const Change& change) {
        if (journal_)
            journal_->record(change);
        changed();
    });

    if (project_.tracks.empty())
    {
        // The three tracks take the ids from `first`, then the figure, scene 1 and the synth's clip in it.
        const auto first = project_.nextId;
        auto figure = demoRegion();
        figure.id = first + 3;
        const Clip riff { first + 5, first + 4, demoClip() };
        history_.apply({ AddTrack { 0, TrackKind::instrument, -1, "Synth", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Kit", "test-kit" },
                         AddTrack { 0, TrackKind::audio, -1, "Audio", {} }, AddRegion { first, figure, -1 }, AddScene { { first + 4, "Scene 1" }, -1 },
                         PutClip { first, riff } },
                       Author { Author::Who::system, {} }, "The demo tracks");
        if (folder_ != juce::File {})
            save();
    }
    changed();

    if (withDevices)
    {
        const auto settings = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("CygnusX2").getChildFile("devices.xml");
        host_ = std::make_unique<io::AudioHost>(engine_, settings);
        problem_ = host_->open();
        host_->setTrackToPlay(synthTrack());
    }
    else
        clock_ = std::make_unique<io::SilentClock>(engine_);
    startTimerHz(timerHz);
}

Studio::~Studio()
{
    stopTimer();
    host_.reset(); // the device stops calling the engine before the engine goes
    clock_.reset();
    if (take_.open)
        finishTake({ false, take_.start, take_.read, take_.channels });
    save();
}

std::shared_ptr<const AudioData> Studio::audio(std::uint64_t recording) const
{
    const auto found = audio_.find(recording);
    return found == audio_.end() ? nullptr : found->second;
}

std::uint64_t Studio::synthTrack() const
{
    return firstTrack(project_, [](const Track& track) { return track.instrument == "test-synth"; });
}

std::uint64_t Studio::kitTrack() const
{
    return firstTrack(project_, [](const Track& track) { return track.instrument == "test-kit"; });
}

std::uint64_t Studio::audioTrack() const
{
    return firstTrack(project_, [](const Track& track) { return track.kind == TrackKind::audio; });
}

void Studio::playOrStop()
{
    if (engine_.readout().playing)
        engine_.stop();
    else
        engine_.play();
}

void Studio::backToStart()
{
    engine_.locate(0);
}

void Studio::toggleClick()
{
    click_ = !click_;
    engine_.setClick(click_);
}

void Studio::toggleRecording()
{
    if (folder_ == juce::File {})
        return say("Recording needs a project folder, and the smoke test has none.");
    engine_.setRecording(!engine_.readout().recording);
}

void Studio::toggleArmed(std::uint64_t track)
{
    if (const auto* found = project_.track(track))
        history_.apply({ Set { Ref::track(track), "armed", !found->armed } }, person, found->armed ? "Disarm" : "Arm");
}

void Studio::toggleMonitor(std::uint64_t track)
{
    if (const auto* found = project_.track(track))
        history_.apply({ Set { Ref::track(track), "monitor", !found->monitor } }, person, "Monitor");
}

void Studio::toggleEcho(std::uint64_t track)
{
    const auto* found = project_.track(track);
    if (found == nullptr)
        return;
    for (const auto& block : found->grid.blocks)
        if (block.kind == "delay")
        {
            history_.apply({ RemoveBlock { block.id } }, person, "Take the echo off");
            return say("The echo is off.");
        }
    // The block's id is chosen here so the cables in the same step can name it.
    const auto id = project_.nextId;
    const auto owner = Ref::track(track);
    const auto outcome = history_.apply({ AddBlock { owner, { id, "delay", { { "time", 375.0 }, { "feedback", 0.35 }, { "mix", 0.3 } } } },
                                          Connect { owner, { { 0, 0 }, { id, 0 } } }, Connect { owner, { { id, 0 }, { 0, 0 } } } },
                                        person, "Put an echo on");
    say(outcome.ok ? juce::String("An echo is on, through the track's grid.") : juce::String(outcome.error.message));
}

void Studio::undo()
{
    const auto outcome = history_.undo();
    say(outcome.ok ? juce::String("Undone.") : juce::String(outcome.error.message));
}

void Studio::redo()
{
    const auto outcome = history_.redo();
    say(outcome.ok ? juce::String("Redone.") : juce::String(outcome.error.message));
}

void Studio::save()
{
    if (folder_ == juce::File {})
        return;
    if (const auto problem = files::save(project_, folder_))
        say("Not saved: " + juce::String(problem->message));
}

void Studio::bounce(std::uint64_t id)
{
    const auto* track = project_.track(id);
    if (track == nullptr || folder_ == juce::File {})
        return;
    if (track->regions.empty())
        return say(juce::String(track->name) + " has no regions to bounce.");

    // Each stretch where the track sounds becomes a file and a region of its own: silence between them is not written.
    const auto& tempos = project_.time.tempos;
    const auto sampleRate = engine_.readout().sampleRate;
    const auto folder = files::audioFolder(folder_);
    const auto name = track->name + " bounce";
    auto next = project_.nextId;
    const auto bounced = next++;
    const auto index = static_cast<int>(std::find_if(project_.tracks.begin(), project_.tracks.end(), [&](const Track& t) { return t.id == id; }) - project_.tracks.begin()) + 1;
    std::vector<Operation> operations { AddTrack { bounced, TrackKind::audio, index, name, {} } };
    double seconds = 0.0;
    for (const auto& span : engine::soundingSpans(project_, id, bounceTail))
    {
        const auto length = tempos.secondsAt(span.to) - tempos.secondsAt(span.from) + bounceTail;
        auto rendered = std::make_shared<AudioData>(engine::renderTrack(project_, lookup(), id, span.from, length, sampleRate));
        const auto file = files::freeFileName(folder, name);
        if (const auto problem = files::writeAudio(folder.getChildFile(file), *rendered))
            return say(juce::String(problem->message));
        const Recording recording { next++, name, file, 2, sampleRate, rendered->frames() };
        Region region;
        region.id = next++;
        region.name = name;
        region.start = span.from;
        region.recording = recording.id;
        region.frames = recording.frames;
        audio_[recording.id] = rendered;
        operations.push_back(AddRecording { recording });
        operations.push_back(AddRegion { bounced, region, -1 });
        seconds += length;
    }
    const auto regions = (operations.size() - 1) / 2;
    const auto outcome = history_.apply(std::move(operations), person, "Bounce " + track->name);
    say(outcome.ok ? juce::String(name) + " is on a new audio track, in " + juce::String(regions) + (regions == 1 ? " region." : " regions.")
                   : juce::String(outcome.error.message));
    log::info("record", "bounced", { { "track", toText(Ref::track(id)) }, { "regions", static_cast<std::int64_t>(regions) }, { "seconds", seconds } });
}

void Studio::launchScene(std::size_t row)
{
    // A project made before scenes existed has none: the first press makes scene 1 with the synth's riff, as a new project
    // has, in one step that undo takes back.
    if (project_.scenes.empty() && row == 0 && synthTrack() != 0)
    {
        const auto scene = project_.nextId;
        history_.apply({ AddScene { { scene, "Scene 1" }, -1 }, PutClip { synthTrack(), Clip { scene + 1, scene, demoClip() } } }, person,
                       "Scene 1 for the keys");
    }
    if (row >= project_.scenes.size())
        return say("There is no scene " + juce::String(row + 1) + " yet.");
    const auto& scene = project_.scenes[row];
    const auto when = whenLaunched(project_, engine_.readout().playing);
    engine_.launchScene(scene.id);
    say(juce::String(scene.name) + " starts " + when + ".");
}

void Studio::backToSong()
{
    engine_.backToSong(0);
    say("Every track goes back to the song " + whenLaunched(project_, engine_.readout().playing) + ".");
}

void Studio::stopClip(std::uint64_t track)
{
    const auto* found = project_.track(track);
    if (found == nullptr)
        return;
    engine_.stopClip(track);
    say(juce::String(found->name) + " stops " + whenLaunched(project_, engine_.readout().playing) + ".");
}

void Studio::toSong(std::uint64_t track, std::size_t row)
{
    const auto* found = project_.track(track);
    if (found == nullptr)
        return;
    if (row >= project_.scenes.size())
        return say("There is no scene " + juce::String(row + 1) + " yet.");
    const auto& scene = project_.scenes[row];
    const auto clip = std::find_if(found->clips.begin(), found->clips.end(), [&](const Clip& c) { return c.scene == scene.id; });
    if (clip == found->clips.end())
        return say(juce::String(found->name) + " has no clip in " + juce::String(scene.name) + ".");

    const auto at = std::max<Ticks>(0, std::llround(engine_.readout().ticks));
    const auto name = juce::String(clip->content.name);
    const auto prepared = clipToSong(project_, clip->id, at, 1);
    if (prepared.error)
        return say(juce::String(prepared.error->message));
    const auto outcome = history_.apply(prepared.operations, person, "To Song");
    const auto where = project_.time.meters.position(at);
    say(outcome.ok ? name + " is in the song at bar " + juce::String(where.bar + 1) + ", beat " + juce::String(where.beat + 1) + "."
                   : juce::String(outcome.error.message));
}

void Studio::timerCallback()
{
    engine_.tidy();
    if (engine_.needsUpdate())
        changed(); // the device changed

    for (const auto& note : engine_.recordedNotes())
        take_.notes.push_back(note);
    for (const auto& event : engine_.recordEvents())
    {
        if (event.started)
            startTake(event);
        else if (take_.open)
            finishTake(event);
    }
    if (take_.open)
        drain(-1);

    // How the audio is doing, in the log, so an agent can tell without anyone listening.
    if (host_ && ++sinceMetrics_ >= metricsEvery)
    {
        sinceMetrics_ = 0;
        const auto readout = engine_.readout();
        std::vector<log::Field> fields { { "load", static_cast<double>(readout.load) },
                                         { "peak_load", static_cast<double>(readout.peakLoad) },
                                         { "overloads", static_cast<std::int64_t>(readout.overloads) },
                                         { "blocks", static_cast<std::int64_t>(readout.blocks) },
                                         { "capture_overruns", static_cast<std::int64_t>(readout.captureOverruns) },
                                         { "playing", readout.playing },
                                         { "recording", readout.recording } };
        // A device that does not count its dropouts says -1: then there is no count to give, rather than a wrong one.
        if (const auto xruns = host_->xruns(); xruns >= 0)
            fields.push_back({ "xruns", static_cast<std::int64_t>(xruns) });
        log::info("audio", "metrics", std::move(fields));
        engine_.resetPeak();
    }
}

void Studio::changed()
{
    for (const auto& problem : engine_.update(project_, lookup()))
        say(juce::String(problem));
}

void Studio::loadAudio()
{
    for (const auto& recording : project_.recordings)
    {
        if (audio_.contains(recording.id))
            continue;
        auto read = files::readAudio(files::audioFolder(folder_).getChildFile(recording.file));
        if (auto* data = std::get_if<std::shared_ptr<const AudioData>>(&read))
            audio_[recording.id] = *data;
        else
            say(juce::String(std::get<Error>(read).message));
    }
}

AudioLookup Studio::lookup()
{
    return [this](std::uint64_t recording) -> std::shared_ptr<const AudioData> {
        const auto found = audio_.find(recording);
        return found == audio_.end() ? nullptr : found->second;
    };
}

void Studio::startTake(const engine::RecordEvent& event)
{
    take_ = {};
    take_.open = true;
    take_.start = event.ticks;
    take_.channels = event.channels;
    take_.read = event.frames;
    const auto folder = files::audioFolder(folder_);
    const auto sampleRate = engine_.readout().sampleRate;
    for (const auto& track : project_.tracks)
        if (track.armed && track.kind == TrackKind::audio && track.input < event.channels)
        {
            Writer writer;
            writer.track = track.id;
            writer.input = track.input;
            writer.channels = std::min(track.inputChannels, event.channels - track.input);
            writer.name = track.name + " take";
            writer.file = std::make_unique<files::AudioFileWriter>(folder.getChildFile(files::freeFileName(folder, writer.name)), sampleRate, writer.channels);
            take_.writers.push_back(std::move(writer));
        }
    say("Recording.");
    log::info("record", "take_started", { { "ticks", event.ticks }, { "audio_tracks", static_cast<std::int64_t>(take_.writers.size()) }, { "inputs", static_cast<std::int64_t>(event.channels) } });
}

void Studio::drain(std::int64_t until)
{
    constexpr int chunk = 4096;
    while (take_.channels > 0)
    {
        auto want = chunk;
        if (until >= 0)
            want = static_cast<int>(std::min<std::int64_t>(chunk, until - take_.read));
        if (want <= 0)
            break;
        interleaved_.resize(static_cast<std::size_t>(want * take_.channels));
        const auto got = engine_.readCapture(interleaved_.data(), want, take_.channels);
        if (got == 0)
            break;
        // Each armed track gets its own inputs, out of the interleaved stream.
        for (auto& writer : take_.writers)
        {
            planar_.resize(static_cast<std::size_t>(writer.channels));
            std::vector<const float*> pointers;
            for (int c = 0; c < writer.channels; ++c)
            {
                auto& channel = planar_[static_cast<std::size_t>(c)];
                channel.resize(static_cast<std::size_t>(got));
                for (int f = 0; f < got; ++f)
                    channel[static_cast<std::size_t>(f)] = interleaved_[static_cast<std::size_t>(f * take_.channels + writer.input + c)];
                pointers.push_back(channel.data());
            }
            writer.file->write(pointers.data(), got);
        }
        take_.read += got;
    }
}

void Studio::finishTake(const engine::RecordEvent& event)
{
    drain(event.frames);
    take_.open = false;
    const auto start = static_cast<Ticks>(std::llround(take_.start));
    const auto end = std::max(start + 1, static_cast<Ticks>(std::llround(event.ticks)));
    auto next = project_.nextId;
    std::vector<Operation> operations;

    // Each armed audio track's file becomes a recording in the pool, and a region where the take began.
    for (auto& writer : take_.writers)
    {
        writer.file->close();
        if (writer.file->frames() == 0)
            continue;
        auto read = files::readAudio(writer.file->file());
        if (!std::holds_alternative<std::shared_ptr<const AudioData>>(read))
            continue;
        const Recording recording { next++, writer.name, writer.file->file().getFileName().toStdString(), writer.channels,
                                    std::get<std::shared_ptr<const AudioData>>(read)->sampleRate, writer.file->frames() };
        audio_[recording.id] = std::get<std::shared_ptr<const AudioData>>(read);
        Region region;
        region.id = next++;
        region.name = recording.name;
        region.start = start;
        region.recording = recording.id;
        region.frames = recording.frames;
        operations.push_back(AddRecording { recording });
        operations.push_back(AddRegion { writer.track, region, -1 });
    }

    // Each armed instrument track's notes become a region of notes: every note on paired with the next off of its number.
    for (const auto& track : project_.tracks)
    {
        if (!track.armed || track.kind != TrackKind::instrument)
            continue;
        Region region;
        region.id = next;
        region.start = start;
        region.length = end - start;
        std::map<int, std::pair<double, float>> held;
        const auto close = [&](int number, double at) {
            const auto [began, velocity] = held[number];
            const auto from = std::max<Ticks>(0, static_cast<Ticks>(std::llround(began)) - start);
            if (from < region.length)
                region.notes.push_back({ from, std::max<Ticks>(1, static_cast<Ticks>(std::llround(at - began))), number,
                                         std::clamp(std::round(static_cast<double>(velocity) * 1000.0) / 1000.0, 0.001, 1.0) });
            held.erase(number);
        };
        for (const auto& note : take_.notes)
        {
            if (note.track != track.id)
                continue;
            if (held.contains(note.number))
                close(note.number, note.ticks);
            if (note.on)
                held[note.number] = { note.ticks, note.velocity };
        }
        while (!held.empty())
            close(held.begin()->first, static_cast<double>(end));
        if (region.notes.empty())
            continue;
        std::sort(region.notes.begin(), region.notes.end(), [](const NoteEvent& a, const NoteEvent& b) { return a.at < b.at; });
        ++next;
        operations.push_back(AddRegion { track.id, region, -1 });
    }

    take_.writers.clear();
    take_.notes.clear();
    if (operations.empty())
        return say("Nothing was recorded: arm a track first.");
    const auto outcome = history_.apply(std::move(operations), person, "Record");
    say(outcome.ok ? juce::String("Recorded.") : juce::String(outcome.error.message));
    log::info("record", "take_finished", { { "ticks", event.ticks }, { "applied", outcome.ok } });
}

void Studio::say(const juce::String& text)
{
    message_ = text;
}

} // namespace cygnus
