#pragma once

#include "core/Operation.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace cygnus {

// Moving material between a track's song lane and its clips, one action either way. These are not operations: each
// returns the operations to apply as one step, so undo, the journal and agents see what was done in their own words.

// What a helper asks for: the operations to apply as one step, or why it cannot be done.
struct Prepared
{
    std::vector<Operation> operations;
    std::optional<Error> error; // set when it cannot be done; then there are no operations
};

// "To Song": a clip's content put on its track's song lane from `at`, `repeats` times one after another (1 to 1000), as
// regions. An audio clip's copies follow each other by its length in time, so they meet at any tempo.
Prepared clipToSong(const Project& project, std::uint64_t clip, Ticks at, int repeats);

// "To Clip": a region put into a scene's slot on its own track, in place of any clip there. The region stays on the lane.
Prepared regionToClip(const Project& project, std::uint64_t region, std::uint64_t scene);

} // namespace cygnus
