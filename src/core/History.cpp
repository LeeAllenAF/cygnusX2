#include "core/History.h"

#include "core/Log.h"

#include <algorithm>
#include <array>

namespace cygnus {

namespace {

constexpr std::array<std::string_view, 4> whoNames { "person", "agent", "controller", "system" };
constexpr std::array<std::string_view, 4> whatNames { "done", "undone", "redone", "taken-back" };

std::vector<Ref> createdBy(const std::vector<Operation>& done)
{
    std::vector<Ref> made;
    for (const auto& operation : done)
    {
        if (const auto* track = std::get_if<AddTrack>(&operation))
            made.push_back(Ref::track(track->id));
        else if (const auto* group = std::get_if<AddGroup>(&operation))
            made.push_back(Ref::group(group->id));
        else if (const auto* bus = std::get_if<AddBus>(&operation))
            made.push_back(Ref::bus(bus->id));
        else if (const auto* scene = std::get_if<AddScene>(&operation))
            made.push_back(Ref::scene(scene->scene.id));
        else if (const auto* clip = std::get_if<PutClip>(&operation))
            made.push_back(Ref::clip(clip->clip.id));
    }
    return made;
}

bool allSets(const std::vector<Operation>& operations)
{
    return std::all_of(operations.begin(), operations.end(), [](const Operation& operation) { return std::holds_alternative<Set>(operation); });
}

// In a list of Sets applied in order, only the last of each property counts. A knob turned for a second would otherwise
// leave a step with a hundred operations.
void keepLastOfEach(std::vector<Operation>& sets)
{
    std::vector<Operation> kept;
    for (auto it = sets.rbegin(); it != sets.rend(); ++it)
    {
        const auto& set = std::get<Set>(*it);
        const auto seen = std::any_of(kept.begin(), kept.end(), [&](const Operation& other) {
            const auto& earlier = std::get<Set>(other);
            return earlier.target == set.target && earlier.property == set.property;
        });
        if (!seen)
            kept.push_back(*it);
    }
    std::reverse(kept.begin(), kept.end());
    sets = std::move(kept);
}

// The value a step last set a property to.
std::optional<Value> lastSetValue(const std::vector<Operation>& done, Ref target, const std::string& property)
{
    for (auto it = done.rbegin(); it != done.rend(); ++it)
        if (const auto* set = std::get_if<Set>(&*it); set != nullptr && set->target == target && set->property == property)
            return set->value;
    return std::nullopt;
}

// A count or an id as a log field. A size converts to it.
std::int64_t whole(std::uint64_t count)
{
    return static_cast<std::int64_t>(count);
}

} // namespace

std::string toText(const Author& author)
{
    const auto who = std::string { whoNames[static_cast<std::size_t>(author.who)] };
    return author.name.empty() ? who : who + ":" + author.name;
}

std::optional<Author> authorFromText(std::string_view text)
{
    const auto colon = text.find(':');
    const auto word = text.substr(0, colon);
    for (std::size_t i = 0; i < whoNames.size(); ++i)
        if (whoNames[i] == word)
            return Author { static_cast<Author::Who>(i), colon == std::string_view::npos ? std::string {} : std::string { text.substr(colon + 1) } };
    return std::nullopt;
}

std::string_view nameOf(Change::What what)
{
    return whatNames[static_cast<std::size_t>(what)];
}

History::History(Project& project) : project_(project) {}

Outcome History::apply(std::vector<Operation> operations, const Author& author, std::string label, std::string gesture)
{
    if (operations.empty())
        return refuse(author, label, { "empty", "There was nothing to change." });
    Batch batch;
    if (auto problem = run(operations, batch))
        return refuse(author, label, *problem);

    const auto turn = openTurnOf(author);
    ++revision_;
    const auto joins = !gesture.empty() && !steps_.empty() && steps_.back().gesture == gesture && steps_.back().author == author
                       && steps_.back().turn == turn;
    if (joins)
    {
        auto& step = steps_.back();
        step.done.insert(step.done.end(), batch.done.begin(), batch.done.end());
        step.undo.insert(step.undo.begin(), batch.undo.begin(), batch.undo.end());
        if (allSets(step.done) && allSets(step.undo))
        {
            keepLastOfEach(step.done);
            keepLastOfEach(step.undo);
        }
        step.revision = revision_;
    }
    else
    {
        steps_.push_back({ revision_, author, label, batch.done, batch.undo, std::move(gesture), turn });
        if (steps_.size() > limit)
            steps_.erase(steps_.begin());
    }
    redo_.clear();

    // A turned knob joins one step many times a second: only its first change is worth a line at the info level.
    log::write(joins ? log::Level::debug : log::Level::info, "edit", "applied",
               { { "author", toText(author) }, { "label", label }, { "operations", whole(batch.done.size()) }, { "revision", whole(revision_) } });
    tell(Change::What::done, author, label, batch.done);
    return { true, {}, revision_, createdBy(batch.done) };
}

void History::endGesture()
{
    if (!steps_.empty())
        steps_.back().gesture.clear();
}

Outcome History::beginTurn(const Author& author, std::string label)
{
    if (openTurnOf(author) != 0)
        return refuse(author, label, { "turn-open", toText(author) + " has a turn open already. End it first." });
    turns_.push_back({ ++lastTurn_, author, label, true });
    if (turns_.size() > limit)
        turns_.erase(turns_.begin());
    log::info("edit", "turn_began", { { "author", toText(author) }, { "label", label }, { "turn", whole(lastTurn_) } });
    return { true, {}, revision_, {} };
}

Outcome History::endTurn(const Author& author)
{
    const auto open = std::find_if(turns_.begin(), turns_.end(), [&](const Turn& turn) { return turn.open && turn.author == author; });
    if (open == turns_.end())
        return refuse(author, "End turn", { "no-turn", toText(author) + " has no turn open." });
    open->open = false;
    log::info("edit", "turn_ended", { { "author", toText(author) }, { "label", open->label }, { "turn", whole(open->id) } });
    return { true, {}, revision_, {} };
}

Outcome History::undo()
{
    if (steps_.empty())
        return refuse(Author { Author::Who::system, {} }, "Undo", { "nothing-to-undo", "There is nothing to undo." });
    auto step = std::move(steps_.back());
    steps_.pop_back();

    Batch batch;
    if (auto problem = run(step.undo, batch))
    {
        const auto author = step.author;
        const auto label = "Undo " + step.label;
        steps_.push_back(std::move(step));
        return refuse(author, label, { "changed-since", "It can no longer be undone: " + problem->message });
    }
    ++revision_;
    log::info("edit", "undone", { { "author", toText(step.author) }, { "label", step.label }, { "revision", whole(revision_) } });
    tell(Change::What::undone, step.author, step.label, batch.done);
    redo_.push_back(std::move(step));
    return { true, {}, revision_, {} };
}

Outcome History::redo()
{
    if (redo_.empty())
        return refuse(Author { Author::Who::system, {} }, "Redo", { "nothing-to-redo", "There is nothing to redo." });
    auto step = std::move(redo_.back());
    redo_.pop_back();

    Batch batch;
    if (auto problem = run(step.done, batch))
    {
        const auto author = step.author;
        const auto label = "Redo " + step.label;
        redo_.push_back(std::move(step));
        return refuse(author, label, { "changed-since", "It can no longer be redone: " + problem->message });
    }
    ++revision_;
    step.revision = revision_;
    step.done = batch.done;
    step.undo = batch.undo;
    log::info("edit", "redone", { { "author", toText(step.author) }, { "label", step.label }, { "revision", whole(revision_) } });
    tell(Change::What::redone, step.author, step.label, batch.done);
    steps_.push_back(std::move(step));
    return { true, {}, revision_, createdBy(batch.done) };
}

Outcome History::takeBack(const Author& whose, const Author& asking)
{
    const auto newest = std::find_if(steps_.rbegin(), steps_.rend(), [&](const Step& step) { return step.author == whose; });
    if (newest == steps_.rend())
        return refuse(asking, "Take back", { "nothing-to-take-back", toText(whose) + " has changed nothing that can be taken back." });

    // The newest step of that author, or every step of its turn; newest first.
    const auto turn = newest->turn;
    const auto newestIndex = static_cast<std::size_t>(steps_.rend() - newest) - 1;
    std::vector<std::size_t> chosen;
    for (std::size_t i = steps_.size(); i-- > 0;)
        if (turn != 0 ? steps_[i].author == whose && steps_[i].turn == turn : i == newestIndex)
            chosen.push_back(i);
    std::string label = newest->label;
    if (const auto found = std::find_if(turns_.begin(), turns_.end(), [&](const Turn& t) { return turn != 0 && t.id == turn; }); found != turns_.end())
        label = found->label;

    // What still stands of each. A property someone else has set since is theirs, and stays.
    std::vector<Operation> operations;
    std::size_t kept = 0;
    for (const auto index : chosen)
    {
        const auto& step = steps_[index];
        for (const auto& operation : step.undo)
        {
            if (const auto* set = std::get_if<Set>(&operation))
            {
                const auto setTo = lastSetValue(step.done, set->target, set->property);
                const auto now = property(project_, set->target, set->property);
                if (setTo && now && *now != *setTo)
                {
                    ++kept;
                    continue;
                }
            }
            operations.push_back(operation);
        }
    }

    Batch batch;
    if (!operations.empty())
        if (auto problem = run(operations, batch))
            return refuse(asking, "Take back " + label, { "changed-since", "It can no longer be taken back: " + problem->message });

    // The steps taken back leave the history, so they are never taken back twice; taking back is a step of its own.
    for (const auto index : chosen)
        steps_.erase(steps_.begin() + static_cast<std::ptrdiff_t>(index));
    ++revision_;
    auto stepLabel = "Take back: " + label;
    steps_.push_back({ revision_, asking, stepLabel, batch.done, batch.undo, {}, 0 });
    redo_.clear();
    log::info("edit", "taken_back",
              { { "whose", toText(whose) }, { "asking", toText(asking) }, { "label", label }, { "operations", whole(batch.done.size()) },
                { "kept", whole(kept) }, { "revision", whole(revision_) } });
    tell(Change::What::takenBack, asking, stepLabel, batch.done);
    return { true, {}, revision_, {} };
}

void History::listen(Listener listener)
{
    listeners_.push_back(std::move(listener));
}

std::optional<Error> History::run(const std::vector<Operation>& operations, Batch& batch)
{
    for (std::size_t i = 0; i < operations.size(); ++i)
    {
        auto result = applyTo(project_, operations[i]);
        if (result.error)
        {
            // Back to where it was: each undo leads to a state that was valid a moment ago, so none of them fails.
            for (const auto& operation : batch.undo)
                applyTo(project_, operation);
            batch = {};
            auto problem = *result.error;
            if (operations.size() > 1)
                problem.message = "Operation " + std::to_string(i + 1) + " of " + std::to_string(operations.size()) + ", "
                                  + std::string { operationName(operations[i]) } + ": " + problem.message + " Nothing was changed.";
            return problem;
        }
        batch.done.push_back(std::move(result.done));
        batch.undo.insert(batch.undo.begin(), result.undo.begin(), result.undo.end());
    }
    return std::nullopt;
}

std::uint64_t History::openTurnOf(const Author& author) const
{
    const auto open = std::find_if(turns_.begin(), turns_.end(), [&](const Turn& turn) { return turn.open && turn.author == author; });
    return open == turns_.end() ? 0 : open->id;
}

void History::tell(Change::What what, const Author& author, const std::string& label, const std::vector<Operation>& applied)
{
    if (listeners_.empty())
        return;
    const Change change { what, revision_, author, label, applied };
    for (const auto& listener : listeners_)
        listener(change);
}

Outcome History::refuse(const Author& author, const std::string& label, Error error)
{
    log::warn("edit", "refused",
              { { "author", toText(author) }, { "label", label }, { "code", error.code }, { "message", error.message } });
    return { false, std::move(error), revision_, {} };
}

} // namespace cygnus
