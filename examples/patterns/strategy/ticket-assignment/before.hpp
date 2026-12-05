#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "desk_types.hpp"

namespace before {

// [snippet:before]
// The three ways of choosing an agent, as names.
enum class Rule { round_robin, least_busy, skill_match };

// Every rule lives inside the desk, selected by a switch.
// The desk owns its agents (moved in by the constructor) and remembers
// which Rule is in force. Adding a rule means editing this class.
class HelpDesk final {
public:
    HelpDesk(std::vector<Agent> agents, Rule rule);

    // Returns the chosen agent's name, or nullopt if nobody is available.
    std::optional<std::string> assign(const Ticket& ticket);
    void set_rule(Rule rule);
    void set_available(std::string_view agent_name, bool available);
    void resolve(std::string_view agent_name);
    std::span<const Agent> agents() const;

private:
    std::vector<Agent> agents_;
    Rule rule_;
    // Round robin's memory of whose turn it is. It sits in the desk even
    // while another rule is in force, and is stale when round robin returns.
    std::size_t next_ = 0;  // used only when rule_ is round_robin
};
// [/snippet:before]

}  // namespace before
