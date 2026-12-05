#include "before.hpp"

namespace before {

// [snippet:before-impl]
// Each `if` is one level, tried from top to bottom, and the first one that
// matches returns at once. So the order of the ifs is the escalation
// order. `return {"faq bot", "..."};` builds the Resolution from a brace
// list: handled_by first, then action.
Resolution route(const Ticket& ticket, const Levels& levels) {
    // Level 1, the bot: only the one topic it has an article for, and only
    // when no money is involved. The topic and the article are written into
    // the code, so a new article means editing this function.
    if (levels.faq_bot && ticket.topic == "password reset" && ticket.refund_cents == 0) {
        return {"faq bot", "sent the article help/reset-password"};
    }
    // Level 2, the billing agent: any billing ticket whose refund is within
    // the agent's limit, including a plain question with no refund at all.
    if (ticket.category == Category::billing && ticket.refund_cents <= levels.agent_limit_cents) {
        if (ticket.refund_cents == 0) {
            return {"billing agent", "answered the question"};
        }
        // format_cents turns cents into dollars for people: 1999 -> "$19.99".
        return {"billing agent", "refunded " + format_cents(ticket.refund_cents)};
    }
    // Level 3, the engineer: technical tickets, except critical ones, which
    // fall through to the manager below.
    if (levels.engineer && ticket.category == Category::technical && ticket.severity != Severity::critical) {
        return {"engineer", "opened a bug report"};
    }
    // Level 4, the manager, in two parts: any critical ticket, whatever its
    // category; then billing refunds above the agent's limit (smaller ones
    // were taken above) and up to the manager's own.
    if (ticket.severity == Severity::critical) {
        return {"manager", "started an incident"};
    }
    if (ticket.category == Category::billing && ticket.refund_cents > 0 &&
        ticket.refund_cents <= levels.manager_limit_cents) {
        return {"manager", "approved a refund of " + format_cents(ticket.refund_cents)};
    }
    // Nobody matched (a legal ticket, or a refund over every limit): the
    // ticket waits for a person, so every ticket still gets a response.
    return {"triage queue", "waiting for a person"};
}
// [/snippet:before-impl]

}  // namespace before
