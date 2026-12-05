#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "desk_types.hpp"

namespace fn {

// [snippet:function-form]
// The strategy as a callable: anything that can be called with a ticket
// and the agents, and returns a choice.
// std::function<R(A, B)> can hold any callable taking (A, B) and returning
// R: a lambda, a plain function, or an object with operator(). It owns a
// copy of what it holds. A default-made std::function is empty.
using ChooseAgent =
    std::function<std::optional<std::size_t>(const Ticket&, std::span<const Agent>)>;

// Factory functions: each returns a new callable for one rule.
ChooseAgent round_robin();  // the lambda keeps its own turn counter
ChooseAgent least_busy_rule();

// The same desk, with the rule stored as a std::function instead of a
// pointer to an interface.
class HelpDesk final {
public:
    // Throws std::invalid_argument if choose is empty.
    HelpDesk(std::vector<Agent> agents, ChooseAgent choose);

    std::optional<std::string> assign(const Ticket& ticket);
    void set_rule(ChooseAgent choose);  // throws std::invalid_argument if empty

private:
    std::vector<Agent> agents_;
    ChooseAgent choose_;  // never empty
};
// [/snippet:function-form]

}  // namespace fn
