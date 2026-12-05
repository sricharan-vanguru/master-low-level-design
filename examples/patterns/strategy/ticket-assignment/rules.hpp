#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "assignment_rule.hpp"

// [snippet:rules]
// The three concrete strategies. Each is `final` (nothing derives from it),
// and `override` makes the compiler check that choose() matches the
// interface exactly.

// Agents take turns, skipping anyone who is unavailable.
class RoundRobin final : public AssignmentRule {
public:
    std::optional<std::size_t> choose(const Ticket& ticket,
                                      std::span<const Agent> agents) override;

private:
    std::size_t next_ = 0;  // whose turn it is: this rule's own state
};

// The available agent with the fewest open tickets (the earliest in the
// list on a tie). It has no state: it looks only at the agents.
class LeastBusy final : public AssignmentRule {
public:
    std::optional<std::size_t> choose(const Ticket& ticket,
                                      std::span<const Agent> agents) override;
};

// The least busy agent with the ticket's skill; anyone least busy if no
// agent with that skill is available. A ticket with no skill can go to
// anyone available.
class SkillMatch final : public AssignmentRule {
public:
    std::optional<std::size_t> choose(const Ticket& ticket,
                                      std::span<const Agent> agents) override;
};
// [/snippet:rules]
