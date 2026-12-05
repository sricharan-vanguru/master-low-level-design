#include "queued_dispatcher.hpp"

#include <exception>
#include <utility>

namespace events {

// [snippet:queued-rules]
// `next_number_++` uses the current number and then adds one. handling_ is
// the event being handled right now (0 when publish is called from a use
// case, between runs), so it becomes the new event's cause. The event is
// moved into the queue, not copied.
void QueuedDispatcher::publish(Event event) {
    queue_.push_back({next_number_++, handling_, std::move(event)});
}

namespace {

// What a handler threw, as text. Anything is recorded, not only
// std::exception, so no failure goes unrecorded.
// A std::exception_ptr holds a caught exception of any type. Throwing it
// again inside a try lets each catch test its type: anything derived from
// std::exception gives its what() text; anything else (such as `throw 42`)
// gives a fixed message.
std::string reason_for(const std::exception_ptr& thrown) {
    try {
        std::rethrow_exception(thrown);
    } catch (const std::exception& error) {
        return error.what();
    } catch (...) {
        return "an exception not derived from std::exception";
    }
}

}  // namespace

// The loop condition is checked after every event, so events that handlers
// publish while this runs are handled in the same call, after everything
// that was already waiting.
void QueuedDispatcher::run() {
    while (!queue_.empty()) {
        // Take the event out before any handler runs, so that it is
        // handled once even if a handler fails.
        // `current` is a local object moved (not copied) from the front, not a
        // reference into queue_, so handlers that push to queue_ cannot disturb it.
        const Queued current = std::move(queue_.front());
        queue_.pop_front();
        handling_ = current.number;  // events published now name this one as cause

        std::string line = "#" + std::to_string(current.number) + " " + describe(current.event);
        if (current.cause != 0) line += " (from #" + std::to_string(current.cause) + ")";
        std::string handled;  // the names of the handlers that ran, for the trace
        const std::vector<Subscribers::Entry>& entries = subscribers_->entries();
        // An index, not a range-for, because a failure records which entry
        // failed so that retry_failures can call exactly that one again.
        for (std::size_t entry = 0; entry < entries.size(); ++entry) {
            // One try per handler: a throw stops only this handler, and the
            // loop goes on to the next entry.
            try {
                // Not this handler's event type: skip it, and leave it out
                // of the trace.
                if (!entries[entry].call(current.event, *this)) continue;
                // `?:` adds ", " before every name but the first.
                handled += (handled.empty() ? "" : ", ") + entries[entry].handler;
            } catch (...) {  // `...` catches an exception of any type
                handled += (handled.empty() ? "" : ", ") + entries[entry].handler + " FAILED";
                // Keep a copy of the event and the entry's index, with one
                // attempt made. std::current_exception() is the exception
                // this catch is handling.
                failures_.push_back({current.number, current.event, entry, entries[entry].handler,
                                     reason_for(std::current_exception()), 1});
            }
        }
        trace_.push_back(line + ": " + (handled.empty() ? "no handlers" : handled));
    }
    handling_ = 0;  // between events again: a use case's publish has no cause
}
// [/snippet:queued-rules]

// [snippet:retry]
// Gives each recorded failure one more attempt, calling only the handler
// that failed (by its entry index), not every handler of the event, so a
// charge that succeeded is not made twice.
void QueuedDispatcher::retry_failures(int max_attempts) {
    std::vector<Failure> again;  // the failures that fail once more
    // std::exchange empties failures_ and hands its old contents to the
    // loop, which works on that returned vector; it lives until the loop
    // ends. Each failure ends up in exactly one place: given_up_, again, or
    // nowhere (it succeeded).
    for (Failure& failure : std::exchange(failures_, {})) {
        // Already tried max_attempts times: stop, and keep it for a person.
        if (failure.attempts >= max_attempts) {
            given_up_.push_back(std::move(failure));
            continue;
        }
        // Events the handler publishes now are queued with this cause.
        handling_ = failure.number;
        std::string line = "retry #" + std::to_string(failure.number) + " " + failure.handler;
        try {
            // The same subscription, with the saved copy of the event.
            subscribers_->entries()[failure.entry].call(failure.event, *this);
            line += ": ok";  // succeeded: the failure is simply not kept
        } catch (...) {
            line += ": FAILED again";
            failure.reason = reason_for(std::current_exception());
            ++failure.attempts;
            again.push_back(std::move(failure));
        }
        trace_.push_back(line);
    }
    handling_ = 0;
    failures_ = std::move(again);  // what is still failing, waiting for the next retry
    // Handle events the retried handlers published. A handler that fails
    // during this run is added to failures_ with one attempt, as usual.
    run();  // events the retried handlers published
}
// [/snippet:retry]

}  // namespace events
