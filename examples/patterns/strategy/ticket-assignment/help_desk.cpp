#include "help_desk.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
std::unique_ptr<AssignmentRule> checked(std::unique_ptr<AssignmentRule> rule) {
    if (!rule) {
        throw std::invalid_argument{"a help desk needs an assignment rule"};
    }
    return rule;
}
}  // namespace

// [snippet:context-impl]
// checked() is a small helper earlier in this file: it throws
// std::invalid_argument if the pointer is null, and otherwise hands the
// same pointer back. std::move passes ownership along each step: from the
// parameter into checked(), and from there into the member.
HelpDesk::HelpDesk(std::vector<Agent> agents, std::unique_ptr<AssignmentRule> rule)
    : agents_{std::move(agents)}, rule_{checked(std::move(rule))} {}

// The whole strategy pattern in one line. rule_->choose(...) is a virtual
// call: it runs the current rule's choose(), whichever class that is. The
// agents_ vector is passed as a read-only span, so the rule cannot change
// it. record_assignment then checks the choice and updates the count.
std::optional<std::string> HelpDesk::assign(const Ticket& ticket) {
    return record_assignment(agents_, rule_->choose(ticket, agents_));
}

// checked() runs first, so a null rule throws before rule_ is touched and
// the old rule stays. Otherwise, assigning to rule_ deletes the old rule
// (and any state it had, such as round robin's turn).
void HelpDesk::set_rule(std::unique_ptr<AssignmentRule> rule) {
    rule_ = checked(std::move(rule));
}
// [/snippet:context-impl]

void HelpDesk::set_available(std::string_view agent_name, bool available) {
    find_agent(agents_, agent_name).available = available;
}

void HelpDesk::resolve(std::string_view agent_name) {
    Agent& agent = find_agent(agents_, agent_name);
    if (agent.open_tickets == 0) {
        throw std::logic_error{agent.name + " has no open tickets"};
    }
    --agent.open_tickets;
}

std::span<const Agent> HelpDesk::agents() const {
    return agents_;
}
