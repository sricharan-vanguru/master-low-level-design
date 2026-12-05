#pragma once

#include <cstddef>
#include <memory>

class ListenerList;  // defined in price_feed.cpp

// [snippet:subscription]
// Proof that a listener is subscribed. Destroying it, or calling cancel,
// unsubscribes. Safe to cancel twice, during a notification, or after
// the feed itself is gone.
//
// The idea is RAII ("resource acquisition is initialization"): the handle
// holds one place in the feed's list, and its destructor gives the place
// back, so the place cannot be forgotten on an early return or exception.
// The handle remembers the list (weakly) and the entry's id number; it
// never touches the listener itself.
class Subscription final {
public:
    Subscription() = default;  // subscribed to nothing
    // Move-only: moving hands the place to a new handle and leaves the old
    // one empty, so exactly one handle owns each place. A copy would mean
    // two handles cancelling one place, so copying is deleted. noexcept:
    // moving cannot throw (a weak_ptr move and a number copy).
    Subscription(Subscription&& other) noexcept;
    Subscription& operator=(Subscription&& other) noexcept;
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    // The RAII step: when the handle goes out of scope, it unsubscribes.
    ~Subscription() { cancel(); }

    // Unsubscribes now, if still subscribed; afterwards the handle is empty.
    void cancel() noexcept;
    // True while this handle still holds a place: it has not been cancelled
    // or moved from, and the feed's list still exists. expired() is true
    // when the weak_ptr is empty or the list it pointed at is gone.
    bool active() const noexcept { return !list_.expired(); }

private:
    // Only PriceFeed may use the private constructor below, so the only way
    // to get a live Subscription is PriceFeed::subscribe.
    friend class PriceFeed;
    Subscription(std::weak_ptr<ListenerList> list, std::size_t id) noexcept
        : list_{std::move(list)}, id_{id} {}

    // A std::weak_ptr points at an object owned by a std::shared_ptr
    // without owning it. It can be asked "is it still there?" (expired) and
    // turned into a shared_ptr for a moment (lock), which is null if the
    // object is gone. So the handle never dangles, even if the feed dies.
    std::weak_ptr<ListenerList> list_;  // does not keep the feed's list alive
    std::size_t id_ = 0;  // which entry in the list is this handle's
};
// [/snippet:subscription]
