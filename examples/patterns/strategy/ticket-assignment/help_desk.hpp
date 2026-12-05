#pragma once

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "assignment_rule.hpp"
#include "desk_types.hpp"

// [snippet:context]
// The context: it owns the agents and one rule, and knows nothing about
// how any particular rule chooses.
class HelpDesk final {
public:
    // Throws std::invalid_argument if rule is null.
    HelpDesk(std::vector<Agent> agents, std::unique_ptr<AssignmentRule> rule);

    // Returns the name of the agent who now has the ticket, or nullopt if
    // nobody is available (the caller keeps the ticket and tries later).
    std::optional<std::string> assign(const Ticket& ticket);

    // Tickets already assigned keep their agent. Throws
    // std::invalid_argument if rule is null.
    void set_rule(std::unique_ptr<AssignmentRule> rule);

    // Both throw std::out_of_range for an unknown name; resolve throws
    // std::logic_error if the agent has no open tickets.
    void set_available(std::string_view agent_name, bool available);
    void resolve(std::string_view agent_name);

    // A read-only view of the desk's own agents, not a copy.
    std::span<const Agent> agents() const;

private:
    std::vector<Agent> agents_;
    // The desk owns its rule: when it is replaced, or the desk is
    // destroyed, the rule is deleted automatically.
    std::unique_ptr<AssignmentRule> rule_;  // never null
};
// [/snippet:context]
