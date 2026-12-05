#pragma once

#include <memory>

#include "handler.hpp"
#include "ticket.hpp"

// [snippet:desk]
// Routes every ticket through one chain. A ticket that no handler takes
// goes to the triage queue, so every ticket gets a response.
// This is the client of the chain: it knows only the first handler, and
// it is the one place where "nobody took it" becomes an answer (FR-3).
class SupportDesk {
public:
    // Takes ownership of the whole chain: the caller passes its
    // unique_ptr with std::move and no longer has it afterwards.
    explicit SupportDesk(std::unique_ptr<Handler> chain);  // throws if null

    // Not const: a ticket that reaches triage adds one to unhandled_.
    Resolution route(const Ticket& ticket);
    // How many tickets so far went to the triage queue.
    int unhandled() const { return unhandled_; }

private:
    std::unique_ptr<Handler> chain_;  // owns the first handler, which owns the rest
    int unhandled_ = 0;
};
// [/snippet:desk]
