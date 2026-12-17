#include "core/Project.h"

#include <algorithm>
#include <array>

namespace cygnus {

namespace {

constexpr std::array<std::string_view, 2> trackKindNames { "instrument", "audio" };

template <typename Thing>
Thing* findById(std::vector<Thing>& things, std::uint64_t id)
{
    const auto found = std::find_if(things.begin(), things.end(), [&](const Thing& thing) { return thing.id == id; });
    return found == things.end() ? nullptr : &*found;
}

template <typename Thing>
const Thing* findById(const std::vector<Thing>& things, std::uint64_t id)
{
    const auto found = std::find_if(things.begin(), things.end(), [&](const Thing& thing) { return thing.id == id; });
    return found == things.end() ? nullptr : &*found;
}

} // namespace

std::string_view nameOf(TrackKind kind)
{
    return trackKindNames[static_cast<std::size_t>(kind)];
}

std::optional<TrackKind> trackKindCalled(std::string_view name)
{
    for (std::size_t i = 0; i < trackKindNames.size(); ++i)
        if (trackKindNames[i] == name)
            return static_cast<TrackKind>(i);
    return std::nullopt;
}

Track* Project::track(std::uint64_t id) { return findById(tracks, id); }
const Track* Project::track(std::uint64_t id) const { return findById(tracks, id); }
Group* Project::group(std::uint64_t id) { return findById(groups, id); }
const Group* Project::group(std::uint64_t id) const { return findById(groups, id); }
Bus* Project::bus(std::uint64_t id) { return findById(busses, id); }
const Bus* Project::bus(std::uint64_t id) const { return findById(busses, id); }

Strip* Project::strip(Ref ref)
{
    return const_cast<Strip*>(static_cast<const Project&>(*this).strip(ref));
}

const Strip* Project::strip(Ref ref) const
{
    if (ref.kind == Kind::track)
        if (const auto* found = track(ref.id))
            return &found->strip;
    if (ref.kind == Kind::bus)
        if (const auto* found = bus(ref.id))
            return &found->strip;
    return nullptr;
}

bool Project::exists(Ref ref) const
{
    switch (ref.kind)
    {
        case Kind::project:
        case Kind::master: return ref.id == 0;
        case Kind::track: return track(ref.id) != nullptr;
        case Kind::group: return group(ref.id) != nullptr;
        case Kind::bus: return bus(ref.id) != nullptr;
        case Kind::recording: return recording(ref.id) != nullptr;
        case Kind::region: return region(ref.id).has_value();
        case Kind::block: return block(ref.id).has_value();
        case Kind::scene: return scene(ref.id) != nullptr;
        case Kind::clip: return clip(ref.id).has_value();
    }
    return false;
}

GridLayout* Project::grid(Ref owner)
{
    return const_cast<GridLayout*>(static_cast<const Project&>(*this).grid(owner));
}

const GridLayout* Project::grid(Ref owner) const
{
    if (owner.kind == Kind::master)
        return &master.grid;
    if (owner.kind == Kind::track)
        if (const auto* found = track(owner.id))
            return &found->grid;
    if (owner.kind == Kind::bus)
        if (const auto* found = bus(owner.id))
            return &found->grid;
    return nullptr;
}

std::optional<Project::BlockPlace> Project::block(std::uint64_t id)
{
    const auto search = [&](Ref owner, GridLayout& layout) -> std::optional<BlockPlace> {
        for (std::size_t i = 0; i < layout.blocks.size(); ++i)
            if (layout.blocks[i].id == id)
                return BlockPlace { owner, &layout, i };
        return std::nullopt;
    };
    for (auto& found : tracks)
        if (auto place = search(Ref::track(found.id), found.grid))
            return place;
    for (auto& found : busses)
        if (auto place = search(Ref::bus(found.id), found.grid))
            return place;
    return search(Ref::master(), master.grid);
}

std::optional<Project::BlockPlace> Project::block(std::uint64_t id) const
{
    return const_cast<Project&>(*this).block(id);
}

std::vector<PortInfo> Project::gridPoints(Ref owner) const
{
    const PortInfo stereo { "in", PortSignal::audio, 2 };
    if (owner.kind != Kind::track)
        return { stereo };
    const auto* found = track(owner.id);
    if (found == nullptr)
        return {};
    if (found->kind == TrackKind::audio)
        return { stereo };
    const auto* instrument = instrumentCalled(found->instrument);
    return instrument == nullptr ? std::vector<PortInfo> {} : instrumentOutputs(*instrument, found->instrumentSettings);
}

Recording* Project::recording(std::uint64_t id) { return findById(recordings, id); }
const Recording* Project::recording(std::uint64_t id) const { return findById(recordings, id); }

std::optional<Project::RegionPlace> Project::region(std::uint64_t id)
{
    for (auto& track : tracks)
        for (std::size_t i = 0; i < track.regions.size(); ++i)
            if (track.regions[i].id == id)
                return RegionPlace { &track, i };
    return std::nullopt;
}

std::optional<Project::RegionPlace> Project::region(std::uint64_t id) const
{
    return const_cast<Project&>(*this).region(id);
}

Ticks Project::endOf(const Track& track, const Region& region) const
{
    if (track.kind == TrackKind::instrument)
        return region.start + region.length;
    const auto* source = recording(region.recording);
    const auto seconds = source == nullptr ? 0.0 : static_cast<double>(region.frames) / source->sampleRate;
    return time.tempos.ticksAt(time.tempos.secondsAt(region.start) + seconds);
}

Scene* Project::scene(std::uint64_t id) { return findById(scenes, id); }
const Scene* Project::scene(std::uint64_t id) const { return findById(scenes, id); }

std::optional<Project::ClipPlace> Project::clip(std::uint64_t id)
{
    for (auto& track : tracks)
        for (std::size_t i = 0; i < track.clips.size(); ++i)
            if (track.clips[i].id == id)
                return ClipPlace { &track, i };
    return std::nullopt;
}

std::optional<Project::ClipPlace> Project::clip(std::uint64_t id) const
{
    return const_cast<Project&>(*this).clip(id);
}

bool Project::reaches(std::uint64_t fromBus, std::uint64_t toBus) const
{
    std::vector<std::uint64_t> waiting { fromBus }, seen;
    while (!waiting.empty())
    {
        const auto at = waiting.back();
        waiting.pop_back();
        if (at == toBus)
            return true;
        if (std::find(seen.begin(), seen.end(), at) != seen.end())
            continue;
        seen.push_back(at);
        if (const auto* found = bus(at))
        {
            if (found->strip.output.kind == Kind::bus)
                waiting.push_back(found->strip.output.id);
            for (const auto& send : found->strip.sends)
                waiting.push_back(send.bus);
        }
    }
    return false;
}

bool Project::within(std::uint64_t inner, std::uint64_t outer) const
{
    // A group's parents can be walked no further than there are groups, which also stops at a loop.
    for (std::size_t steps = 0; inner != 0 && steps <= groups.size(); ++steps)
    {
        if (inner == outer)
            return true;
        const auto* found = group(inner);
        inner = found == nullptr ? 0 : found->parent;
    }
    return false;
}

} // namespace cygnus
