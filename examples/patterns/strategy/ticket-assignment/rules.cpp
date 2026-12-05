#include "rules.hpp"

// [snippet:rules-impl]
// The ticket does not matter to round robin. Writing its name as a comment,
// /*ticket*/, documents the parameter without an "unused" warning.
// Tries each agent at most once, starting at next_ and wrapping round the
// end of the list with %. The first available agent is chosen, and the turn
// moves to the one after them. If nobody is available, it returns nullopt
// and next_ is unchanged. (With no agents at all, the loop never runs, so
// there is no % by zero.)
std::optional<std::size_t> RoundRobin::choose(const Ticket& /*ticket*/,
                                              std::span<const Agent> agents) {
    for (std::size_t step = 0; step < agents.size(); ++step) {
        const std::size_t i = (next_ + step) % agents.size();  // step places after next_
        if (agents[i].available) {
            next_ = (i + 1) % agents.size();  // next time, start after this agent
            return i;  // a std::size_t converts to std::optional<std::size_t> holding it
        }
    }
    return std::nullopt;
}

// All the work is in the shared helper; this class just names the choice.

std::optional<std::size_t> LeastBusy::choose(const Ticket& /*ticket*/,
                                             std::span<const Agent> agents) {
    return least_busy(agents);
}

// The `if` declares `skilled` (the optional result) and tests it in one
// go: the condition is true if it holds an index. If no available agent
// has the skill, fall back to the least busy available agent of all.
std::optional<std::size_t> SkillMatch::choose(const Ticket& ticket,
                                              std::span<const Agent> agents) {
    if (const auto skilled = least_busy(agents, ticket.skill)) {
        return skilled;
    }
    return least_busy(agents);
}
// [/snippet:rules-impl]
