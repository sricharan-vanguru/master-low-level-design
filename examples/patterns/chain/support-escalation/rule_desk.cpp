#include "rule_desk.hpp"

#include <stdexcept>
#include <utility>

// [snippet:rule-desk-impl]
// A default-constructed std::function holds nothing, and calling it would
// throw std::bad_function_call later, in the middle of routing. So an
// empty rule is refused here, at once: `!rule` is true when it is empty.
void RuleDesk::add(Rule rule) {
    if (!rule) {
        throw std::invalid_argument("a rule must not be empty");
    }
    rules_.push_back(std::move(rule));  // move the callable in, not copy it
}

// The same loop as Handler::handle, over a vector instead of links: the
// first rule whose answer holds a Resolution wins, and later rules are not
// called. rule(ticket) calls whatever the std::function holds.
Resolution RuleDesk::route(const Ticket& ticket) {
    for (const Rule& rule : rules_) {
        if (auto resolution = rule(ticket)) {
            return *resolution;
        }
    }
    ++unhandled_;
    return Resolution{"triage queue", "waiting for a person"};
}
// [/snippet:rule-desk-impl]

// [snippet:rule-desk-setup]
// Builds the standard team's routing as four lambdas, one per level, in the
// same order and with the same rules as the standard chain in main.cpp.
// Each lambda states its return type, `-> std::optional<Resolution>`,
// because it returns both a Resolution and std::nullopt; with no stated
// type, the compiler could not pick one from two different kinds of value.
RuleDesk make_standard_rule_desk() {
    RuleDesk desk;
    // The bot. Captures nothing (`[]`); its one topic and article are
    // written into the lambda, where the FaqBot class takes a map.
    desk.add([](const Ticket& t) -> std::optional<Resolution> {
        if (t.topic == "password reset" && t.refund_cents == 0) {
            return Resolution{"faq bot", "sent the article help/reset-password"};
        }
        return std::nullopt;
    });
    // The billing agent. `[limit = 50'00]` is an init-capture: the lambda
    // gets its own int named `limit`, set to 5000 cents ($50.00), stored
    // inside it like the refund_limit_cents_ member of BillingAgent.
    desk.add([limit = 50'00](const Ticket& t) -> std::optional<Resolution> {
        if (t.category != Category::billing || t.refund_cents > limit) {
            return std::nullopt;
        }
        if (t.refund_cents == 0) {
            return Resolution{"billing agent", "answered the question"};
        }
        return Resolution{"billing agent", "refunded " + format_cents(t.refund_cents)};
    });
    // The engineer: technical tickets that are not critical.
    desk.add([](const Ticket& t) -> std::optional<Resolution> {
        if (t.category != Category::technical || t.severity == Severity::critical) {
            return std::nullopt;
        }
        return Resolution{"engineer", "opened a bug report"};
    });
    // The manager, with its own captured limit of $500.00.
    desk.add([limit = 500'00](const Ticket& t) -> std::optional<Resolution> {
        if (t.severity == Severity::critical) {
            return Resolution{"manager", "started an incident"};
        }
        if (t.category == Category::billing && t.refund_cents > 0 && t.refund_cents <= limit) {
            return Resolution{"manager", "approved a refund of " + format_cents(t.refund_cents)};
        }
        return std::nullopt;
    });
    // Returned by value: the vector of rules goes to the caller without a
    // copy (the compiler moves it, or builds it in place).
    return desk;
}
// [/snippet:rule-desk-setup]
