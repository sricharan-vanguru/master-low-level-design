#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <utility>

namespace ui {

namespace detail {

struct Slots {
    std::map<std::size_t, std::function<void()>> slots;  // in connection order
    std::size_t next_id = 1;
};

}  // namespace detail

// [snippet:signal]
// Proof of a connection: destroying it, or calling cancel, disconnects.
// It holds the signal's slots weakly, so it may outlive the signal.
// What it stores: a std::weak_ptr to the signal's table of slots (the
// table, detail::Slots, maps a number to each connected function) and the
// number of its own entry. A weak_ptr does not keep the table alive; it
// can only ask "does the table still exist?" (lock). This is RAII: the
// connection lasts exactly as long as this object, with no manual
// "unsubscribe" call to forget.
class Subscription {
public:
    Subscription() = default;  // connected to nothing
    // Move-only, like std::unique_ptr: one connection has one owner.
    // The defaulted move constructor moves the weak_ptr, which leaves
    // `other` empty, so only the new object will ever disconnect.
    Subscription(Subscription&& other) noexcept = default;
    // Move assignment replaces this connection with `other`'s: first
    // disconnect whatever this object held, then take over `other`'s
    // table pointer and id. `this != &other` guards against `s = std::move(s)`,
    // which would otherwise cancel the very connection it means to keep.
    Subscription& operator=(Subscription&& other) noexcept {
        if (this != &other) {
            cancel();
            slots_ = std::move(other.slots_);  // other.slots_ is now empty
            id_ = other.id_;
        }
        return *this;
    }
    // No copies: two objects owning one connection would both erase it.
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    ~Subscription() { cancel(); }  // destroying the proof disconnects

    // Disconnects now; safe to call more than once, and after the signal
    // is gone. lock() turns the weak_ptr into a shared_ptr if the table
    // still exists, or an empty one (false in the `if`) if the signal has
    // been destroyed. Only in the first case is there an entry to erase.
    // Then reset() empties the weak_ptr, so a second cancel does nothing.
    // noexcept: it is called from the destructor, which must not throw.
    void cancel() noexcept {
        if (const std::shared_ptr<detail::Slots> slots = slots_.lock()) slots->slots.erase(id_);
        slots_.reset();
    }

private:
    // Only Signal::connect may make a live Subscription: the constructor
    // that takes a table and an id is private, and `friend` lets Signal
    // call it.
    friend class Signal;
    Subscription(std::weak_ptr<detail::Slots> slots, std::size_t id)
        : slots_{std::move(slots)}, id_{id} {}

    std::weak_ptr<detail::Slots> slots_;  // empty when connected to nothing
    std::size_t id_ = 0;                  // the key of this slot in the table
};

// "Something changed": calls every connected slot, in connection order.
// A slot must not connect or cancel while it is being called; the
// Observer page shows a list that allows that.
// A "slot" is one connected function. The signal owns the table of slots
// through a std::shared_ptr; each Subscription points at the same table
// through a std::weak_ptr. When the signal is destroyed, the table goes
// with it, and every Subscription's lock() then finds nothing.
class Signal {
public:
    Signal() = default;
    Signal(const Signal&) = delete;  // a copy would share the slots
    Signal& operator=(const Signal&) = delete;

    // const: connecting does not change the thing being observed.
    // It still compiles, because `const` here protects the shared_ptr
    // member, not the table it points to.
    // Steps: take the next unused number (next_id++ gives the current
    // value, then adds one), store the function under that number, and
    // return a Subscription that remembers the table and the number.
    // Numbers only grow, and std::map keeps its keys sorted, so walking
    // the map visits slots in the order they were connected.
    [[nodiscard]] Subscription connect(std::function<void()> slot) const {
        const std::size_t id = slots_->next_id++;
        slots_->slots.emplace(id, std::move(slot));  // move the function in, no copy
        return Subscription{slots_, id};  // the shared_ptr converts to a weak_ptr
    }

    // Calls every connected function, one after another, before returning.
    // Each entry is a (number, function) pair: entry.second is the
    // function, and the `()` after it calls it.
    void emit() const {
        for (const auto& entry : slots_->slots) entry.second();
    }

private:
    // Made once, when the Signal is built. make_shared creates the table
    // and the shared_ptr that owns it in one step.
    std::shared_ptr<detail::Slots> slots_ = std::make_shared<detail::Slots>();
};
// [/snippet:signal]

}  // namespace ui
