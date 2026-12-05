#pragma once

#include "event.hpp"

namespace events {

// [snippet:sync-dispatcher]
// Calls every matching handler before publish returns, in subscription
// order. An event a handler publishes is handled at once, inside that
// handler's call. An exception from a handler leaves publish at once:
// later handlers for the event do not run.
// `final`: no class can derive from it. `override` asks the compiler to
// check that publish really replaces Publisher's virtual function.
class SyncDispatcher final : public Publisher {
public:
    // `subscribers` must outlive this dispatcher.
    explicit SyncDispatcher(const Subscribers& subscribers) : subscribers_{&subscribers} {}

    // Offers the event to every entry in turn. An entry for another type
    // returns false and does nothing. `*this` is passed as the Publisher, so
    // a handler that publishes calls this same function again: a nested
    // call that finishes before the loop here moves on to the next entry.
    // No try/catch: a handler's exception leaves the loop and goes out
    // through publish to the use case, and then to its caller.
    void publish(Event event) override {
        for (const Subscribers::Entry& entry : subscribers_->entries()) entry.call(event, *this);
    }

private:
    const Subscribers* subscribers_;  // non-owning, never null
};
// [/snippet:sync-dispatcher]

}  // namespace events
