#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "ticket.hpp"

// [snippet:rule-desk]
// The same routing as a list of functions, tried in order.
// `using Rule = ...` gives a short name to a long type. std::function<R(A)>
// can hold any callable (a lambda, a plain function, an object with an
// operator()) that takes an A and returns an R. Here: it takes a ticket
// and returns a resolution, or nothing for "not mine", exactly like
// Handler::try_handle.
using Rule = std::function<std::optional<Resolution>(const Ticket&)>;

// Holds the rules in one vector, in the order they were added, and owns
// them by value: there are no links between rules, so the order is in one
// place and there is no recursive destruction.
class RuleDesk {
public:
    void add(Rule rule);  // throws if empty

    // Tries each rule in order; the triage queue if none takes the ticket.
    Resolution route(const Ticket& ticket);
    int unhandled() const { return unhandled_; }

private:
    std::vector<Rule> rules_;
    int unhandled_ = 0;
};
// [/snippet:rule-desk]

RuleDesk make_standard_rule_desk();
