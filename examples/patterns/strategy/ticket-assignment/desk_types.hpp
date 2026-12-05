#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The data every version shares.

// [snippet:data]
// Plain data, with no rules of its own. Every desk owns its agents; a
// ticket is only borrowed while it is being assigned.
struct Agent {
    std::string name;
    std::vector<std::string> skills;  // e.g. "billing", "network"
    bool available = true;  // false while offline: no rule may choose them
    int open_tickets = 0;   // tickets given to them and not yet resolved
};

struct Ticket {
    int id;
    std::string subject;
    std::string skill;  // the skill it needs; empty if any agent will do
};
// [/snippet:data]

// [snippet:helpers]
// True if `skill` is in agent.skills. std::string_view is a read-only view
// of some text, so a literal like "billing" can be passed without copying.
bool has_skill(const Agent& agent, std::string_view skill);

// std::span<const Agent> is a read-only view of agents stored next to each
// other, such as a std::vector<Agent>, which converts to it without a copy.
// The `= {}` default makes `skill` empty, meaning "any skill".

// The index of the available agent with the fewest open tickets, the
// earliest in the list on a tie. If `skill` is not empty, only agents with
// that skill count. Returns nullopt if no agent qualifies.
std::optional<std::size_t> least_busy(std::span<const Agent> agents, std::string_view skill = {});

// Gives the ticket to agents[chosen], or does nothing if chosen is empty.
// Returns the agent's name. Throws std::logic_error if chosen is out of
// range or names an unavailable agent: a rule must never do that.
// This is the only function that changes an agent's count, and it checks
// the rule's answer before it changes anything.
std::optional<std::string> record_assignment(std::vector<Agent>& agents,
                                             std::optional<std::size_t> chosen);
// [/snippet:helpers]

// Throws std::out_of_range if no agent has that name.
Agent& find_agent(std::vector<Agent>& agents, std::string_view name);
