#include "agent/Events.h"

#include <algorithm>

namespace cygnus::agent {

std::string sseText(const Event& event)
{
    std::string text = "event: " + event.name + "\n";
    if (event.revision != 0)
        text += "id: " + std::to_string(event.revision) + "\n";
    return text + "data: " + event.data + "\n\n";
}

std::optional<Event> Events::Follower::next(std::chrono::milliseconds limit)
{
    std::unique_lock guard { lock_ };
    arrived_.wait_for(guard, limit, [this] { return !queue_.empty() || lost_ || closed_; });
    if (queue_.empty() || lost_)
        return std::nullopt;
    auto event = std::move(queue_.front());
    queue_.pop_front();
    return event;
}

bool Events::Follower::lost() const
{
    const std::scoped_lock guard { lock_ };
    return lost_;
}

bool Events::Follower::closed() const
{
    const std::scoped_lock guard { lock_ };
    return closed_ && queue_.empty();
}

void Events::begin(std::uint64_t revision)
{
    const std::scoped_lock guard { lock_ };
    changes_.clear();
    revision_ = revision;
}

void Events::publish(Event event)
{
    const std::scoped_lock guard { lock_ };
    if (event.revision != 0)
    {
        revision_ = event.revision;
        changes_.push_back(event);
        if (changes_.size() > kept)
            changes_.pop_front();
    }
    std::erase_if(followers_, [](const std::weak_ptr<Follower>& follower) { return follower.expired(); });
    for (const auto& weak : followers_)
    {
        const auto follower = weak.lock();
        if (!follower)
            continue;
        {
            const std::scoped_lock queue { follower->lock_ };
            if (follower->lost_)
                continue;
            if (follower->queue_.size() >= backlog)
            {
                follower->lost_ = true;
                follower->queue_.clear();
            }
            else
                follower->queue_.push_back(event);
        }
        follower->arrived_.notify_one();
    }
}

std::variant<std::shared_ptr<Events::Follower>, Error> Events::follow(std::optional<std::uint64_t> since)
{
    const std::scoped_lock guard { lock_ };
    auto follower = std::make_shared<Follower>();
    if (since)
    {
        // Revisions go up by one a change, so the kept ones cover `since` when the oldest is at most one past it.
        const auto oldest = changes_.empty() ? revision_ + 1 : changes_.front().revision;
        if (*since > revision_ || *since + 1 < oldest)
            return Error { "cannot-replay",
                           "The changes after revision " + std::to_string(*since) + " are not kept (the project is at revision "
                               + std::to_string(revision_) + "). Read the state again and follow from its revision." };
        for (const auto& change : changes_)
            if (change.revision > *since)
                follower->queue_.push_back(change);
    }
    // Says where following begins, after anything replayed: every change after this revision will come.
    follower->queue_.push_back({ "ready", "{\"revision\":" + std::to_string(revision_) + "}", 0 });
    followers_.push_back(follower);
    return follower;
}

std::uint64_t Events::revision() const
{
    const std::scoped_lock guard { lock_ };
    return revision_;
}

std::size_t Events::followers() const
{
    const std::scoped_lock guard { lock_ };
    return static_cast<std::size_t>(std::count_if(followers_.begin(), followers_.end(), [](const auto& follower) { return !follower.expired(); }));
}

void Events::close()
{
    const std::scoped_lock guard { lock_ };
    for (const auto& weak : followers_)
        if (const auto follower = weak.lock())
        {
            {
                const std::scoped_lock queue { follower->lock_ };
                follower->closed_ = true;
            }
            follower->arrived_.notify_one();
        }
}

} // namespace cygnus::agent
