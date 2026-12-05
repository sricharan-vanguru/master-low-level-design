#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <vector>

#include "event.hpp"

namespace events {

// [snippet:queued-dispatcher]
// Holds published events until run() is called, then handles them
// oldest first, including events published by handlers while it runs.
// A handler that throws is recorded as a failure; the other handlers,
// and later events, still run.
class QueuedDispatcher final : public Publisher {
public:
    // `subscribers` must outlive this dispatcher.
    explicit QueuedDispatcher(const Subscribers& subscribers) : subscribers_{&subscribers} {}

    // publish runs no handler: it numbers the event (1, 2, 3, ... for the
    // dispatcher's whole life), notes which event was being handled when it
    // was published, and adds it to the back of the queue.
    void publish(Event event) override;  // only queues it
    // Handles queued events, oldest first, until the queue is empty. Never
    // throws for a handler's failure: each one is caught and kept in
    // failures().
    void run();                          // until the queue is empty

    // Runs each failed handler once more, oldest first, then run(). A
    // failure that has had `max_attempts` attempts is not retried: it
    // moves to given_up(), for a person to look at.
    void retry_failures(int max_attempts);

    // One handler that threw for one event: enough to run exactly that
    // handler again with a copy of the same event, and to report why.
    struct Failure {
        std::size_t number;  // the event's number, as in the trace
        Event event;
        std::size_t entry;  // which subscription failed, as an index into entries()
        std::string handler;
        std::string reason;  // what the latest attempt threw, as text
        int attempts;        // how many times this handler has tried this event
    };
    std::size_t pending() const { return queue_.size(); }
    const std::vector<Failure>& failures() const { return failures_; }
    const std::vector<Failure>& given_up() const { return given_up_; }
    const std::vector<std::string>& trace() const { return trace_; }  // one line per handling

private:
    // One waiting event, with its number and the number of its cause.
    struct Queued {
        std::size_t number;
        std::size_t cause;  // the event being handled when this was published; 0 if none
        Event event;
    };

    const Subscribers* subscribers_;  // non-owning, never null
    // A deque: run takes from the front while handlers add to the back.
    std::deque<Queued> queue_;
    std::vector<Failure> failures_;
    std::vector<Failure> given_up_;
    std::vector<std::string> trace_;
    std::size_t next_number_ = 1;
    std::size_t handling_ = 0;  // the number of the event being handled; 0 between events
};
// [/snippet:queued-dispatcher]

}  // namespace events
