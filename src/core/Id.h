#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace cygnus {

// What a reference names. The words are used by agents and saved in projects: never change one, only add.
enum class Kind : std::uint8_t
{
    project,
    master,
    track,
    group,
    bus,
    recording,
    region,
    block,
    scene,
    clip,
};

std::string_view nameOf(Kind kind);
std::optional<Kind> kindCalled(std::string_view name);

// One thing in a project. Ids are handed out by the project, never reused and never changed, so an undo step, an agent or
// a saved link can hold one while things are added, moved and taken away around it. The project and the master are one of
// a kind, and have the id 0.
struct Ref
{
    Kind kind = Kind::project;
    std::uint64_t id = 0;

    auto operator<=>(const Ref&) const = default;

    static constexpr Ref project() { return { Kind::project, 0 }; }
    static constexpr Ref master() { return { Kind::master, 0 }; }
    static constexpr Ref track(std::uint64_t number) { return { Kind::track, number }; }
    static constexpr Ref group(std::uint64_t number) { return { Kind::group, number }; }
    static constexpr Ref bus(std::uint64_t number) { return { Kind::bus, number }; }
    static constexpr Ref recording(std::uint64_t number) { return { Kind::recording, number }; }
    static constexpr Ref region(std::uint64_t number) { return { Kind::region, number }; }
    static constexpr Ref block(std::uint64_t number) { return { Kind::block, number }; }
    static constexpr Ref scene(std::uint64_t number) { return { Kind::scene, number }; }
    static constexpr Ref clip(std::uint64_t number) { return { Kind::clip, number }; }
};

// How agents and saved projects write a reference: "track:12", "bus:3", "master", "project".
std::string toText(Ref ref);
std::optional<Ref> refFromText(std::string_view text);

} // namespace cygnus
