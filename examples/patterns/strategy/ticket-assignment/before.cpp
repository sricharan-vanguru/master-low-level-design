#include "before.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace before {

HelpDesk::HelpDesk(std::vector<Agent> agents, Rule rule)
    : agents_{std::move(agents)}, rule_{rule} {}

// [snippet:before-assign]
// Each case works out `chosen`, the index of the agent to get the ticket
// (left empty if nobody can), and one shared line at the end records it.
std::optional<std::string> HelpDesk::assign(const Ticket& ticket) {
    std::optional<std::size_t> chosen;  // starts empty: nobody chosen yet
    switch (rule_) {
        case Rule::round_robin:
            // Try each agent at most once, starting with the one whose turn
            // it is. `% agents_.size()` wraps past the end back to index 0:
            // with 3 agents and next_ = 2, the tries are 2, 0, 1.
            for (std::size_t step = 0; step < agents_.size(); ++step) {
                const std::size_t i = (next_ + step) % agents_.size();
                if (agents_[i].available) {
                    chosen = i;
                    next_ = (i + 1) % agents_.size();  // the turn after this agent's
                    break;  // leaves the for loop only
                }
            }
            break;  // leaves the switch
        case Rule::least_busy:
            chosen = least_busy(agents_);
            break;
        case Rule::skill_match:
            // The least busy agent with the skill; if there is none, anyone.
            chosen = least_busy(agents_, ticket.skill);
            if (!chosen) {
                chosen = least_busy(agents_);
            }
            break;
    }
    return record_assignment(agents_, chosen);
}
// [/snippet:before-assign]

void HelpDesk::set_rule(Rule rule) {
    rule_ = rule;
}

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

}  // namespace before
