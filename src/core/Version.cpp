#include "core/Version.h"

#include "BuildInfo.h"

namespace cygnus {

Version version()
{
    return { buildinfo::number, buildinfo::label, buildinfo::commit, buildinfo::changed };
}

std::string describe(const Version& version)
{
    std::string text { version.number };
    if (!version.label.empty())
        text += "-" + std::string { version.label };
    if (!version.commit.empty())
        text += " (" + std::string { version.commit } + (version.changed ? ", uncommitted changes)" : ")");
    return text;
}

} // namespace cygnus
