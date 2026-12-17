#pragma once

#include "core/Operation.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace cygnus {

// Who made a change: the person, an agent, a controller, or the app itself.
struct Author
{
    enum class Who : std::uint8_t
    {
        person,
        agent,
        controller,
        system,
    };

    Who who = Who::person;
    std::string name; // which agent or controller, such as "bandmate"; empty for the person

    bool operator==(const Author&) const = default;

    static Author person() { return {}; }
    static Author agent(std::string name) { return { Who::agent, std::move(name) }; }
};

// "person", "agent:bandmate", "controller:MPK49", "system".
std::string toText(const Author& author);
std::optional<Author> authorFromText(std::string_view text);

// One step of undo: what one change did, and how to take it back.
struct Step
{
    std::uint64_t revision = 0;  // the project's revision once it was made
    Author author;
    std::string label;           // what it did, in a few words: "Add track"
    std::vector<Operation> done;
    std::vector<Operation> undo; // in the order to apply them
    std::string gesture;         // while not empty, the next change of the same gesture and author joins this step
    std::uint64_t turn = 0;      // the agent's turn it belongs to, or 0
};

// An agent's turn: changes it makes as one piece of work, shown together and taken back together.
struct Turn
{
    std::uint64_t id = 0;
    Author author;
    std::string label;
    bool open = true;
};

// What came of asking for a change.
struct Outcome
{
    bool ok = true;
    Error error;                // when not ok
    std::uint64_t revision = 0; // the project's revision afterwards
    std::vector<Ref> created;   // what was made, such as a new track
};

// What was applied to the project, told to whoever listens: the window, the agent port, the journal.
struct Change
{
    enum class What : std::uint8_t
    {
        done,
        undone,
        redone,
        takenBack,
    };

    What what = What::done;
    std::uint64_t revision = 0;
    Author author;
    std::string label;
    std::vector<Operation> applied; // as applied, in order: replaying them on the project before does the same again
};

std::string_view nameOf(Change::What what);

// The one way a project changes. Every change goes through here, as operations, so it can be undone, logged, saved in the
// journal and told to the window and to agents. A change of several operations is all or nothing.
class History
{
public:
    explicit History(Project& project);

    const Project& project() const { return project_; }
    std::uint64_t revision() const { return revision_; }

    // Applies operations as one step. With a gesture, such as a knob being turned, changes of the same gesture and author
    // join one step until endGesture().
    Outcome apply(std::vector<Operation> operations, const Author& author, std::string label, std::string gesture = {});
    void endGesture();

    // An agent's turn: every change it makes until endTurn() is part of the turn, and is taken back with it.
    Outcome beginTurn(const Author& author, std::string label);
    Outcome endTurn(const Author& author);

    // Undo and redo the newest step, whoever made it.
    Outcome undo();
    Outcome redo();
    bool canUndo() const { return !steps_.empty(); }
    bool canRedo() const { return !redo_.empty(); }

    // Takes back the newest step of one author, or its whole turn, even when others have changed things since. What others
    // changed since is kept: a property set again by someone else stays as they set it. The taking back is itself a step,
    // made by `asking`, so it can be undone.
    Outcome takeBack(const Author& whose, const Author& asking);

    const std::vector<Step>& steps() const { return steps_; }
    const std::vector<Turn>& turns() const { return turns_; }

    using Listener = std::function<void(const Change&)>;
    void listen(Listener listener);

    std::size_t limit = 500; // steps kept for undo

private:
    struct Batch
    {
        std::vector<Operation> done, undo;
    };

    std::optional<Error> run(const std::vector<Operation>& operations, Batch& batch);
    std::uint64_t openTurnOf(const Author& author) const;
    void tell(Change::What what, const Author& author, const std::string& label, const std::vector<Operation>& applied);
    Outcome refuse(const Author& author, const std::string& label, Error error);

    Project& project_;
    std::uint64_t revision_ = 0;
    std::uint64_t lastTurn_ = 0;
    std::vector<Step> steps_, redo_;
    std::vector<Turn> turns_;
    std::vector<Listener> listeners_;
};

} // namespace cygnus
