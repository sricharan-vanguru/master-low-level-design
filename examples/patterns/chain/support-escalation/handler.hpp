#pragma once

#include <memory>
#include <optional>

#include "ticket.hpp"

// [snippet:handler]
// The base of every level in the chain. It does two jobs: it holds the
// link to the next handler, and it walks the chain (handle). Each concrete
// handler adds only its own rule, by overriding try_handle. A Handler
// cannot be created on its own: try_handle is pure virtual (= 0), and the
// constructor is protected.
class Handler {
public:
    // No copying (= delete): a copy would have to share the rest of the
    // chain, which a unique_ptr cannot do, or copy all of it. Declaring
    // these also means the compiler writes no move operations, so a
    // handler cannot be moved either; it is always reached by pointer or
    // reference.
    Handler(const Handler&) = delete;
    Handler& operator=(const Handler&) = delete;
    // Virtual, because the chain deletes handlers through a
    // unique_ptr<Handler>: this makes sure a Manager's own destructor runs.
    virtual ~Handler() = default;

    // Links `next` after this handler and returns it, so links can be
    // written one after another. Throws if `next` is null or this handler
    // already has a next one.
    // `next` is taken by value: the caller hands over ownership with a
    // temporary from std::make_unique, or with std::move.
    Handler& then(std::unique_ptr<Handler> next);

    // Offers the ticket to this handler, then to each one after it, and
    // returns the first resolution; nothing if no handler takes it.
    // Not virtual: this one loop is the only passing-on code, so no
    // handler can forget to pass a ticket along. [[nodiscard]] makes the
    // compiler warn if a caller drops the answer, and with it the chance
    // to notice "nobody took it".
    [[nodiscard]] std::optional<Resolution> handle(const Ticket& ticket) const;

protected:
    // Protected: only derived classes (FaqBot, Manager, ...) can call it.
    Handler() = default;

    // One handler's own decision: a resolution, or nothing to pass it on.
    // Returning std::nullopt means "not mine"; it is not an error.
    virtual std::optional<Resolution> try_handle(const Ticket& ticket) const = 0;

private:
    // Null for the last handler. Each handler owns the one after it, so
    // the first handler owns, and in the end destroys, the whole chain.
    std::unique_ptr<Handler> next_;  // owns the rest of the chain
};
// [/snippet:handler]
