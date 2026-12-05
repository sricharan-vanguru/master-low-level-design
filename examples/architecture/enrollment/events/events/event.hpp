#pragma once

#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "events.hpp"
#include "fee_charged.hpp"

namespace events {

// [snippet:event]
// Every event the application passes between its components. A closed
// list: a handler for a type that is not here does not compile, and a
// new event is one more line here.
// A std::variant holds exactly one of the listed types at a time and
// remembers which. The first three are the course's own events from the
// domain; FeeCharged is billing's. An Event holds its data by value, so
// a queued Event stays valid after whatever published it is gone.
using Event = std::variant<domain::StudentSeated, domain::StudentWaitlisted,
                           domain::StudentPromoted, billing::FeeCharged>;

// One line of text for an event, used in the queued dispatcher's trace.
std::string describe(const Event& event);  // "S1 seated in CS101"

// What a handler may do with the dispatcher it was called from: publish
// follow-up events. It cannot subscribe or run the queue.
// An interface: `= 0` makes publish pure virtual, so each dispatcher
// (SyncDispatcher, QueuedDispatcher) supplies its own version, and the use
// case calls whichever one it was given without knowing which.
class Publisher {
public:
    // Takes the event by value: the dispatcher gets its own copy (or a
    // moved one) and can keep it as long as it likes.
    virtual void publish(Event event) = 0;

protected:
    // Protected and non-virtual: code that only has a Publisher& cannot
    // delete the dispatcher through it. Nobody owns a dispatcher through
    // this interface; it is only lent to use cases and handlers.
    ~Publisher() = default;
};
// [/snippet:event]

// [snippet:subscribers]
// Who handles what, filled in once at start-up and then only read. Each
// handler has a name, used in traces and failure records.
// Both dispatchers read the same Subscribers, so the wiring is written once.
class Subscribers {
public:
    // Subscribes `handle` to events of type E, as in
    // on<domain::StudentSeated>("billing", ...). E is a template parameter
    // the caller writes in the angle brackets. std::function can hold any
    // callable with the right signature, such as a lambda. The typed
    // handler is wrapped in an untyped one that takes any Event, so all
    // entries can live in one vector whatever type each one wants.
    template <typename E>
    void on(std::string handler, std::function<void(const E&, Publisher&)> handle) {
        // The wrapper lambda keeps its own `handle`: the init-capture
        // `handle = std::move(handle)` moves the std::function into it.
        entries_.push_back(
            {std::move(handler), [handle = std::move(handle)](const Event& event, Publisher& out) {
                 // std::get_if gives a pointer to the E inside the variant
                 // if it holds an E right now, and nullptr if it holds any
                 // other type. It does not compile if E is not in Event.
                 const E* wanted = std::get_if<E>(&event);  // E must be one of Event's types
                 if (wanted == nullptr) return false;  // not this handler's type: skip
                 handle(*wanted, out);  // may publish follow-up events through `out`
                 return true;
             }});
    }

    // One subscription: the handler's name, and the wrapper that calls it.
    struct Entry {
        std::string handler;
        // Returns false, and does nothing, for an event of another type.
        std::function<bool(const Event&, Publisher&)> call;
    };
    const std::vector<Entry>& entries() const { return entries_; }  // in subscription order

private:
    std::vector<Entry> entries_;
};
// [/snippet:subscribers]

}  // namespace events
