#include "core/History.h"
#include "core/Log.h"

#include <catch2/catch_test_macros.hpp>

using namespace cygnus;

namespace {

const Author person = Author::person();
const Author agent = Author::agent("bandmate");

// Collects the log while a test runs, and lets go of it afterwards.
struct LogWatch
{
    std::shared_ptr<log::MemorySink> sink = std::make_shared<log::MemorySink>();
    LogWatch() { log::use(sink); }
    ~LogWatch() { log::use(nullptr); }
};

} // namespace

TEST_CASE("A change of several operations is all or nothing", "[history]")
{
    LogWatch watch;
    Project project;
    History history { project };

    const auto outcome = history.apply({ AddTrack {}, Set { Ref::track(1), "level", 99.0 } }, person, "Add a loud track");
    CHECK_FALSE(outcome.ok);
    CHECK(outcome.error.code == "out-of-range");
    CHECK(project.tracks.empty());
    CHECK(history.revision() == 0);
    CHECK_FALSE(history.canUndo());
    CHECK(watch.sink->has("edit", "refused"));
}

TEST_CASE("Undo and redo bring the project back exactly, ids and all", "[history]")
{
    Project project;
    History history { project };
    const Project empty = project;

    const auto added = history.apply({ AddTrack { 0, TrackKind::audio, -1, "Vocal" }, AddBus {} }, person, "Add");
    REQUIRE(added.ok);
    REQUIRE(added.created == std::vector<Ref> { Ref::track(1), Ref::bus(2) });
    const Project withTrack = project;

    REQUIRE(history.undo().ok);
    CHECK(project.tracks.empty());
    CHECK(project.busses.empty());
    REQUIRE(history.redo().ok);
    CHECK(project == withTrack);

    REQUIRE(history.undo().ok);
    CHECK(project.tracks == empty.tracks);
    CHECK_FALSE(history.undo().ok); // nothing left
}

TEST_CASE("A new change ends what could be redone", "[history]")
{
    Project project;
    History history { project };
    history.apply({ AddTrack {} }, person, "Add");
    history.undo();
    REQUIRE(history.canRedo());
    history.apply({ AddBus {} }, person, "Add bus");
    CHECK_FALSE(history.canRedo());
}

TEST_CASE("Turning a knob is one step, however many changes it sends", "[history]")
{
    Project project;
    History history { project };
    history.apply({ AddTrack {} }, person, "Add");

    for (const auto level : { -1.0, -2.0, -3.0, -4.0 })
        REQUIRE(history.apply({ Set { Ref::track(1), "level", level } }, person, "Level", "knob").ok);
    CHECK(history.steps().size() == 2);
    CHECK(history.steps().back().undo.size() == 1);

    history.endGesture();
    history.apply({ Set { Ref::track(1), "level", -5.0 } }, person, "Level", "knob");
    CHECK(history.steps().size() == 3);

    history.undo();
    history.undo();
    CHECK(project.tracks[0].strip.levelDb == 0.0);
}

TEST_CASE("An agent's turn is taken back whole, keeping what the person changed since", "[history]")
{
    Project project;
    History history { project };
    history.apply({ AddTrack {}, AddTrack {} }, person, "Two tracks");

    REQUIRE(history.beginTurn(agent, "Make it darker").ok);
    history.apply({ Set { Ref::track(1), "name", std::string { "Pad" } } }, agent, "Rename");
    history.apply({ Set { Ref::track(1), "level", -3.0 }, Set { Ref::track(2), "pan", 0.5 } }, agent, "Mix");
    REQUIRE(history.endTurn(agent).ok);

    // The person moves one of the same faders after the agent did.
    history.apply({ Set { Ref::track(1), "level", -10.0 } }, person, "Level");

    const auto outcome = history.takeBack(agent, person);
    REQUIRE(outcome.ok);
    CHECK(project.tracks[0].name == "Instrument 1");
    CHECK(project.tracks[1].strip.pan == 0.0);
    CHECK(project.tracks[0].strip.levelDb == -10.0); // the person's, kept
    CHECK(history.steps().back().label == "Take back: Make it darker");

    // Taking back is a step too: undo brings the agent's work back.
    REQUIRE(history.undo().ok);
    CHECK(project.tracks[0].name == "Pad");
}

TEST_CASE("Only one turn of an author is open at a time", "[history]")
{
    Project project;
    History history { project };
    REQUIRE(history.beginTurn(agent, "One").ok);
    CHECK(history.beginTurn(agent, "Two").error.code == "turn-open");
    REQUIRE(history.endTurn(agent).ok);
    CHECK(history.endTurn(agent).error.code == "no-turn");
    CHECK(history.takeBack(agent, person).error.code == "nothing-to-take-back");
}

TEST_CASE("Listeners hear every change as it was applied", "[history]")
{
    LogWatch watch;
    Project project;
    History history { project };
    std::vector<Change::What> heard;
    history.listen([&](const Change& change) { heard.push_back(change.what); });

    history.apply({ AddTrack {} }, person, "Add");
    history.undo();
    history.redo();
    CHECK(heard == std::vector { Change::What::done, Change::What::undone, Change::What::redone });
    CHECK(watch.sink->has("edit", "applied"));
    CHECK(watch.sink->has("edit", "undone"));
}

TEST_CASE("Authors read and write as text", "[history]")
{
    CHECK(toText(agent) == "agent:bandmate");
    CHECK(toText(person) == "person");
    CHECK(authorFromText("controller:MPK49") == Author { Author::Who::controller, "MPK49" });
    CHECK_FALSE(authorFromText("robot"));
}

TEST_CASE("History keeps a limited number of steps", "[history]")
{
    Project project;
    History history { project };
    history.limit = 3;
    for (int i = 0; i < 5; ++i)
        history.apply({ AddTrack {} }, person, "Add");
    CHECK(history.steps().size() == 3);
}
