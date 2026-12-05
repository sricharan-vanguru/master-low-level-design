#pragma once

#include "ticket.hpp"

// [snippet:before]
namespace before {

// The settings a team can change: a flag to switch the bot or the engineer
// off, and the largest refund, in cents, that the agent and the manager
// may approve. There is no flag for the billing agent or the manager, and
// no setting for the order: both are fixed inside route().
struct Levels {
    bool faq_bot = true;
    bool engineer = true;
    // The ' is a digit separator: the compiler ignores it, and it is there
    // only for the reader. 50'00 is 5000 cents ($50.00); 500'00 is $500.00.
    int agent_limit_cents = 50'00;
    int manager_limit_cents = 500'00;
};

// Decides who resolves the ticket, in one function. The ticket and the
// levels are borrowed by const reference: route reads them and changes
// neither. It always returns an answer: a ticket that no level takes gets
// the triage queue.
Resolution route(const Ticket& ticket, const Levels& levels);

}  // namespace before
// [/snippet:before]
