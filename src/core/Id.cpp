#include "core/Id.h"

#include <array>
#include <charconv>

namespace cygnus {

namespace {

constexpr std::array<std::string_view, 10> kindNames { "project", "master", "track", "group", "bus", "recording", "region", "block", "scene", "clip" };

} // namespace

std::string_view nameOf(Kind kind)
{
    return kindNames[static_cast<std::size_t>(kind)];
}

std::optional<Kind> kindCalled(std::string_view name)
{
    for (std::size_t i = 0; i < kindNames.size(); ++i)
        if (kindNames[i] == name)
            return static_cast<Kind>(i);
    return std::nullopt;
}

std::string toText(Ref ref)
{
    if (ref.kind == Kind::project || ref.kind == Kind::master)
        return std::string { nameOf(ref.kind) };
    return std::string { nameOf(ref.kind) } + ":" + std::to_string(ref.id);
}

std::optional<Ref> refFromText(std::string_view text)
{
    const auto colon = text.find(':');
    const auto kind = kindCalled(text.substr(0, colon));
    if (!kind)
        return std::nullopt;
    if (*kind == Kind::project || *kind == Kind::master)
        return colon == std::string_view::npos ? std::optional { Ref { *kind, 0 } } : std::nullopt;
    if (colon == std::string_view::npos)
        return std::nullopt;

    std::uint64_t id = 0;
    const auto digits = text.substr(colon + 1);
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), id);
    if (error != std::errc {} || end != digits.data() + digits.size() || id == 0)
        return std::nullopt;
    return Ref { *kind, id };
}

} // namespace cygnus
