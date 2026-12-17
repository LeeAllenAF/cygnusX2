#pragma once

#include <string>
#include <string_view>

namespace cygnus {

struct Version
{
    std::string_view number; // "1.0.0", from project() in CMakeLists.txt
    std::string_view label;  // "beta", or empty for a release
    std::string_view commit; // the commit it was built from, or empty when built outside git
    bool changed = false;    // built with changes that were not committed
};

// The version of this build.
Version version();

// How the version reads to a player, such as "1.0.0-beta (c25ee94)".
std::string describe(const Version& version);

} // namespace cygnus
