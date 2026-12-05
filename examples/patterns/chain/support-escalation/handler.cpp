#include "handler.hpp"

#include <stdexcept>
#include <utility>

// [snippet:handler-impl]
// Adds one link: `next` becomes the handler after this one. Two refusals,
// in this order: a null `next` throws std::invalid_argument; a handler
// that is already linked throws std::logic_error, because replacing
// next_ would silently destroy the rest of the chain. On either throw,
// nothing is linked, and the refused handler is destroyed with the
// parameter that owns it.
Handler& Handler::then(std::unique_ptr<Handler> next) {
    if (!next) {
        throw std::invalid_argument("the next handler must not be null");
    }
    if (next_) {
        throw std::logic_error("this handler already has a next handler");
    }
    // std::move hands ownership from the parameter to next_; afterwards
    // `next` is null and next_ owns the new handler.
    next_ = std::move(next);
    // Return the handler just linked (not this one), so that
    // a.then(b).then(c) links c after b, building a -> b -> c.
    return *next_;
}

// Walks the chain from this handler to the end and returns the first
// answer. `current` is a plain, non-owning pointer: it only visits the
// handlers, which the chain still owns. next_.get() reads the raw pointer
// inside a unique_ptr without taking ownership; it is nullptr after the
// last handler, which ends the loop.
std::optional<Resolution> Handler::handle(const Ticket& ticket) const {
    for (const Handler* current = this; current != nullptr; current = current->next_.get()) {
        // An if with a declaration: call this handler's own rule and keep
        // the result. An optional converts to true only if it holds a
        // Resolution, so the first handler that takes the ticket ends the
        // walk, and the handlers after it are never asked.
        if (auto resolution = current->try_handle(ticket)) {
            return resolution;
        }
    }
    // Every handler said "not mine": tell the caller nobody took it.
    return std::nullopt;
}
// [/snippet:handler-impl]
