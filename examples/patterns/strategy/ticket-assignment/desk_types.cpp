#include "desk_types.hpp"

#include <algorithm>
#include <stdexcept>

bool has_skill(const Agent& agent, std::string_view skill) {
    return std::find(agent.skills.begin(), agent.skills.end(), skill) != agent.skills.end();
}

std::optional<std::size_t> least_busy(std::span<const Agent> agents, std::string_view skill) {
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const Agent& agent = agents[i];
        if (!agent.available || (!skill.empty() && !has_skill(agent, skill))) {
            continue;
        }
        if (!best || agent.open_tickets < agents[*best].open_tickets) {
            best = i;
        }
    }
    return best;
}

std::optional<std::string> record_assignment(std::vector<Agent>& agents,
                                             std::optional<std::size_t> chosen) {
    if (!chosen) {
        return std::nullopt;
    }
    if (*chosen >= agents.size() || !agents[*chosen].available) {
        throw std::logic_error{"the assignment rule chose an agent who cannot take tickets"};
    }
    Agent& agent = agents[*chosen];
    ++agent.open_tickets;
    return agent.name;
}

Agent& find_agent(std::vector<Agent>& agents, std::string_view name) {
    const auto found = std::find_if(agents.begin(), agents.end(),
                                    [name](const Agent& agent) { return agent.name == name; });
    if (found == agents.end()) {
        throw std::out_of_range{"no agent called " + std::string{name}};
    }
    return *found;
}
