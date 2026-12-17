#pragma once

#include "core/Operation.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace cygnus::agent {

// Something that happened, as a server-sent event: "change" for a step of history, "transport" for the transport.
struct Event
{
    std::string name;
    std::string data;           // one line of JSON
    std::uint64_t revision = 0; // a change's revision, which is its event id; 0 for others
};

// The text of one server-sent event, ending in its blank line.
std::string sseText(const Event& event);

// Hands every event to whoever follows, and keeps the latest changes so one who reconnects can catch up.
class Events
{
public:
    static constexpr std::size_t kept = 256;     // changes kept to replay
    static constexpr std::size_t backlog = 1024; // events one follower may fall behind before it is let go

    // One follower's queue. Its connection takes events from it; publishing never waits for the connection.
    class Follower
    {
    public:
        // The next event, waiting up to `limit` for one. Nothing if none came, or the follower was let go.
        std::optional<Event> next(std::chrono::milliseconds limit);
        bool lost() const;   // fell too far behind and was let go
        bool closed() const; // the events stopped: the port is closing

    private:
        friend class Events;
        mutable std::mutex lock_;
        std::condition_variable arrived_;
        std::deque<Event> queue_;
        bool lost_ = false, closed_ = false;
    };

    // The revision at which events begin, before anything is published.
    void begin(std::uint64_t revision);

    // From any thread; takes a short lock and never waits on a follower.
    void publish(Event event);

    // Follows from now, or from just after `since`: the changes since then are queued first, then a "ready" event with the
    // revision following begins at. Refused with "cannot-replay"
    // when they are no longer kept, or the revision is not one there has been.
    std::variant<std::shared_ptr<Follower>, Error> follow(std::optional<std::uint64_t> since);

    std::uint64_t revision() const;
    std::size_t followers() const;

    // Every follower is told the events have stopped.
    void close();

private:
    mutable std::mutex lock_;
    std::deque<Event> changes_;
    std::uint64_t revision_ = 0;
    std::vector<std::weak_ptr<Follower>> followers_;
};

} // namespace cygnus::agent
