#include "core/Clips.h"

#include <string>
#include <utility>

namespace cygnus {

namespace {

constexpr int mostRepeats = 1000;

Prepared cannot(std::string code, std::string message)
{
    return { {}, Error { std::move(code), std::move(message) } };
}

} // namespace

Prepared clipToSong(const Project& project, std::uint64_t clip, Ticks at, int repeats)
{
    const auto place = project.clip(clip);
    if (!place)
        return cannot("not-found", "There is no " + toText(Ref::clip(clip)) + ".");
    if (at < 0)
        return cannot("out-of-range", "A clip goes into the song at a position of 0 or later.");
    if (repeats < 1 || repeats > mostRepeats)
        return cannot("out-of-range", "A clip goes into the song 1 to 1000 times.");

    const auto& track = *place->track;
    Prepared prepared;
    auto region = place->clip().content;
    region.id = 0;
    region.start = at;
    for (int i = 0; i < repeats; ++i)
    {
        prepared.operations.push_back(AddRegion { track.id, region, -1 });
        region.start = project.endOf(track, region);
    }
    return prepared;
}

Prepared regionToClip(const Project& project, std::uint64_t region, std::uint64_t scene)
{
    const auto place = project.region(region);
    if (!place)
        return cannot("not-found", "There is no " + toText(Ref::region(region)) + ".");
    if (project.scene(scene) == nullptr)
        return cannot("not-found", "There is no " + toText(Ref::scene(scene)) + ".");
    Clip made;
    made.scene = scene;
    made.content = place->region();
    made.content.id = 0;
    made.content.start = 0;
    return { { PutClip { place->track->id, std::move(made) } }, std::nullopt };
}

} // namespace cygnus
