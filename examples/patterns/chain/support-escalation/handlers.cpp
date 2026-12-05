#include "handlers.hpp"

#include <stdexcept>
#include <utility>

namespace {
int checked_limit(int cents) {
    if (cents < 0) {
        throw std::invalid_argument("a refund limit must not be negative");
    }
    return cents;
}
}  // namespace

// [snippet:handlers-impl]
// std::move hands the map's contents to the member instead of copying
// them a second time.
FaqBot::FaqBot(std::map<std::string, std::string> articles) : articles_{std::move(articles)} {}

// Takes the ticket only if there is an article for its topic and it asks
// for no money; anything else goes on down the chain.
std::optional<Resolution> FaqBot::try_handle(const Ticket& ticket) const {
    // find returns an iterator to the matching (topic, article) pair, or
    // articles_.end() if the topic is not in the map.
    const auto found = articles_.find(ticket.topic);
    if (found == articles_.end() || ticket.refund_cents > 0) {
        return std::nullopt;  // not mine: pass it on
    }
    // found->second is the article, the value half of the pair.
    return Resolution{"faq bot", "sent the article " + found->second};
}

// checked_limit is a small helper earlier in this file (not shown): it
// returns the limit unchanged, or throws std::invalid_argument if it is
// negative. Calling it in the member initialiser means a BillingAgent with
// a bad limit is never created.
BillingAgent::BillingAgent(int refund_limit_cents) : refund_limit_cents_{checked_limit(refund_limit_cents)} {}

std::optional<Resolution> BillingAgent::try_handle(const Ticket& ticket) const {
    // Not billing, or more money than this agent may give: not mine. The
    // limit itself is allowed, because the test is `>`, not `>=`.
    if (ticket.category != Category::billing || ticket.refund_cents > refund_limit_cents_) {
        return std::nullopt;
    }
    if (ticket.refund_cents == 0) {
        return Resolution{"billing agent", "answered the question"};
    }
    return Resolution{"billing agent", "refunded " + format_cents(ticket.refund_cents)};
}

// A critical technical ticket is declined here, so that it reaches the
// manager later in the chain.
std::optional<Resolution> Engineer::try_handle(const Ticket& ticket) const {
    if (ticket.category != Category::technical || ticket.severity == Severity::critical) {
        return std::nullopt;
    }
    return Resolution{"engineer", "opened a bug report"};
}

Manager::Manager(int refund_limit_cents) : refund_limit_cents_{checked_limit(refund_limit_cents)} {}

// Two rules, checked in order: any critical ticket, of any category,
// starts an incident; otherwise a billing refund above 0 and within the
// limit is approved. Everything else, including a billing question with no
// refund, is passed on.
std::optional<Resolution> Manager::try_handle(const Ticket& ticket) const {
    if (ticket.severity == Severity::critical) {
        return Resolution{"manager", "started an incident"};
    }
    if (ticket.category == Category::billing && ticket.refund_cents > 0 && ticket.refund_cents <= refund_limit_cents_) {
        return Resolution{"manager", "approved a refund of " + format_cents(ticket.refund_cents)};
    }
    return std::nullopt;
}
// [/snippet:handlers-impl]
