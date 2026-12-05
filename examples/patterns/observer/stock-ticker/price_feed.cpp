#include "price_feed.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

// [snippet:list]
// The feed's list of listeners. A cancelled entry is only marked during a
// notification, and removed when the outermost notification ends, so the
// loop in publish never sees the vector change under it.
// Its members are public because only this file can see the class: the
// feed, the Round guard, and Subscription::cancel are its only users.
class ListenerList {
public:
    // One subscribed listener. The id is the number the Subscription handle
    // remembers; ids are never reused, so an old handle cannot cancel
    // someone else's entry.
    struct Entry {
        std::size_t id;
        PriceListener* listener;  // null once cancelled
    };

    std::vector<Entry> entries;  // in subscription order, the order of calls
    std::size_t next_id = 1;     // the id the next subscribe will hand out
    int depth = 0;  // how many publish calls are running (nested ones count)

    // Called by Subscription::cancel. Marks the entry with this id as
    // cancelled by setting its pointer to null (if the entry was already
    // removed, nothing matches and nothing happens), then lets sweep decide
    // whether it is safe to remove it now.
    void cancel(std::size_t id) noexcept {
        for (Entry& entry : entries) {
            if (entry.id == id) {
                entry.listener = nullptr;
            }
        }
        sweep();
    }

    // Removes every cancelled entry, but only when no publish is running
    // (depth == 0). During a notification it does nothing, so the vector
    // keeps its size and order while a loop is walking it. std::erase_if
    // (C++20) removes every element the lambda says yes to.
    void sweep() noexcept {
        if (depth == 0) {
            std::erase_if(entries, [](const Entry& entry) { return entry.listener == nullptr; });
        }
    }
};
// [/snippet:list]

// [snippet:feed-impl]
// std::make_shared creates the empty list and the shared_ptr that owns it,
// so listeners_ is never null from the start.
PriceFeed::PriceFeed() : listeners_{std::make_shared<ListenerList>()} {}

// Gives the listener a fresh id, stores its address at the end of the
// list, and returns a handle for that id. `next_id++` uses the current
// value, then adds one for next time. Passing listeners_ (a shared_ptr) to
// the Subscription's weak_ptr parameter makes a weak_ptr to the same list,
// without adding an owner. If push_back has to grow the vector, it moves
// the entries to new memory; that is why publish reads entries by index.
Subscription PriceFeed::subscribe(PriceListener& listener) {
    const std::size_t id = listeners_->next_id++;
    listeners_->entries.push_back({id, &listener});
    return Subscription{listeners_, id};
}

namespace {
// Counts one running notification, and sweeps when the last one ends,
// even if a listener throws. An RAII guard: the constructor raises depth,
// and the destructor lowers it again. A destructor runs however the scope
// is left, by a normal return or by an exception passing through, so depth
// can never be left too high. Not copyable: one guard, one count.
class Round final {
public:
    explicit Round(ListenerList& list) : list_{list} { ++list_.depth; }
    // sweep removes cancelled entries only when depth is back to 0, that is
    // when the outermost publish is ending; an inner round leaves them.
    ~Round() {
        --list_.depth;
        list_.sweep();
    }
    Round(const Round&) = delete;
    Round& operator=(const Round&) = delete;
private:
    ListenerList& list_;
};
}  // namespace

// One round of notification. A listener's on_price may cancel any
// subscription, subscribe, publish again, or throw; the guard and the
// loop below are written so that each of those is safe.
void PriceFeed::publish(const PriceUpdate& update) {
    // A reference to the list itself (the object, not the pointer), to
    // keep the lines below short.
    ListenerList& list = *listeners_;
    // From here to the end of the function, depth is one higher, so no
    // cancel can remove entries while the loop runs.
    const Round round{list};
    // Listeners added during this round wait for the next update.
    // (Nothing is removed during a round, so the first `count` entries keep
    // their indexes, and index i is always inside the vector.)
    const std::size_t count = list.entries.size();
    for (std::size_t i = 0; i < count; ++i) {
        // Read the entry again each time: a listener may have cancelled it,
        // and a subscribe may have moved the vector's storage.
        // `if (T* p = ...)` declares p and tests it in one go: the body runs
        // only if the pointer is not null, that is, not cancelled.
        if (PriceListener* listener = list.entries[i].listener) {
            listener->on_price(update);  // virtual call: the real listener's code
        }
    }
}  // `round` is destroyed here: depth goes down, and sweep may run

// Counts the entries that are not cancelled. During a round the vector may
// still hold marked entries, so entries.size() would be wrong. count_if
// returns a signed number, so static_cast turns it into std::size_t.
std::size_t PriceFeed::listener_count() const {
    return static_cast<std::size_t>(std::count_if(
        listeners_->entries.begin(), listeners_->entries.end(),
        [](const ListenerList::Entry& entry) { return entry.listener != nullptr; }));
}
// [/snippet:feed-impl]

// [snippet:subscription-impl]
// Move constructor: the new handle takes over other's place. other.list_
// is moved from and then reset() to make sure it is empty, so when other
// is destroyed, its cancel finds no list and does nothing. Only one handle
// ever cancels a place.
Subscription::Subscription(Subscription&& other) noexcept
    : list_{std::move(other.list_)}, id_{other.id_} {
    other.list_.reset();
}

// Move assignment, as in `kept = std::move(first);`. This handle may
// already hold a place of its own, so it cancels that one first, then
// takes over other's place and empties other. The `this != &other` test
// makes `x = std::move(x)` do nothing, instead of cancelling x's own place.
Subscription& Subscription::operator=(Subscription&& other) noexcept {
    if (this != &other) {
        cancel();  // give up what this handle held before
        list_ = std::move(other.list_);
        id_ = other.id_;
        other.list_.reset();
    }
    return *this;
}

// lock() turns the weak_ptr into a shared_ptr: the list if it still
// exists, or null if the feed (and so the list) is gone or this handle is
// empty. Only a live list is told to mark the entry. Either way, list_ is
// reset afterwards, so a second cancel (or the destructor's) does nothing.
void Subscription::cancel() noexcept {
    if (const std::shared_ptr<ListenerList> list = list_.lock()) {
        list->cancel(id_);
    }
    list_.reset();  // the feed is gone, or this handle is done
}
// [/snippet:subscription-impl]
