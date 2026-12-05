#include "desk.hpp"

#include <stdexcept>
#include <utility>

// [snippet:desk-impl]
// The chain is moved into chain_ first, then checked. Throwing
// std::invalid_argument for a null chain means a SupportDesk that exists
// always has a first handler, so route can call chain_->handle without
// checking for null.
SupportDesk::SupportDesk(std::unique_ptr<Handler> chain) : chain_{std::move(chain)} {
    if (!chain_) {
        throw std::invalid_argument("a support desk needs at least one handler");
    }
}

Resolution SupportDesk::route(const Ticket& ticket) {
    // Ask the chain. If some handler took the ticket, the optional holds
    // its answer; *resolution copies that Resolution out of the optional.
    if (auto resolution = chain_->handle(ticket)) {
        return *resolution;
    }
    // Nobody took it: count it, so someone can watch the number, and send
    // it to a person instead of dropping it.
    ++unhandled_;
    return Resolution{"triage queue", "waiting for a person"};
}
// [/snippet:desk-impl]
