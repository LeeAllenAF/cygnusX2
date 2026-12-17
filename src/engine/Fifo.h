#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <type_traits>

namespace cygnus::engine {

// A queue from one thread to one other that never waits, locks or allocates: how the message thread and the MIDI thread
// hand things to the audio thread, and how it hands back what it let go of. When it is full, push says so and drops
// nothing already in it.
template <typename Item, std::size_t Capacity>
class Fifo
{
    static_assert(std::is_trivially_copyable_v<Item>, "items are copied by value, without allocating");

public:
    bool push(const Item& item)
    {
        const auto write = write_.load(std::memory_order_relaxed);
        const auto next = (write + 1) % slots;
        if (next == read_.load(std::memory_order_acquire))
            return false;
        items_[write] = item;
        write_.store(next, std::memory_order_release);
        return true;
    }

    std::optional<Item> pop()
    {
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire))
            return std::nullopt;
        const auto item = items_[read];
        read_.store((read + 1) % slots, std::memory_order_release);
        return item;
    }

    // For the pushing thread: whether a push would fail now.
    bool full() const
    {
        return (write_.load(std::memory_order_relaxed) + 1) % slots == read_.load(std::memory_order_acquire);
    }

private:
    static constexpr std::size_t slots = Capacity + 1; // one stays empty, to tell full from empty

    std::array<Item, slots> items_ {};
    std::atomic<std::size_t> write_ { 0 };
    std::atomic<std::size_t> read_ { 0 };
};

} // namespace cygnus::engine
