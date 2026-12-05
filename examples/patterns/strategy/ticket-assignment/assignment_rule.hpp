#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "desk_types.hpp"

// [snippet:strategy]
// The strategy: one way of choosing who gets a ticket.
// An interface: it has no data, and its one function is pure virtual
// (`= 0`), so every concrete rule must supply its own choose().
class AssignmentRule {
public:
    // virtual, so that the desk's std::unique_ptr<AssignmentRule> destroys
    // the real rule (say, a RoundRobin) correctly.
    virtual ~AssignmentRule() = default;

    // Returns the index in `agents` of an available agent, or nullopt if
    // nobody can take the ticket. Not const: a rule may remember earlier
    // choices. The agents are read-only: a rule chooses, it does not assign.
    virtual std::optional<std::size_t> choose(const Ticket& ticket,
                                              std::span<const Agent> agents) = 0;

protected:
    // protected: only a derived rule can create the base part, so nobody
    // can make a bare AssignmentRule.
    AssignmentRule() = default;
    // Only derived classes may copy or move the base part (no slicing).
    AssignmentRule(const AssignmentRule&) = default;
    AssignmentRule& operator=(const AssignmentRule&) = default;
};
// [/snippet:strategy]
