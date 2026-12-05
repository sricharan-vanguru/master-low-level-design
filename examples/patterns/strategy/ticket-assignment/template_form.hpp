#pragma once

#include <concepts>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "desk_types.hpp"

namespace tmpl {

// [snippet:template-form]
// The strategy as a type chosen when the program is compiled.
// A concept is a named yes/no test on a type. AssignmentPolicy<Rule> is
// true if, given a Rule called rule, a ticket, and a span of agents, the
// call rule.choose(ticket, agents) compiles and returns exactly a
// std::optional<std::size_t>. The `requires(...)` parameters are only
// names for writing the test; nothing is created or called.
template <typename Rule>
concept AssignmentPolicy =
    requires(Rule& rule, const Ticket& ticket, std::span<const Agent> agents) {
        { rule.choose(ticket, agents) } -> std::same_as<std::optional<std::size_t>>;
    };

// The desk is a class template: Rule is filled in when it is used, as in
// HelpDesk<LeastBusy>. `template <AssignmentPolicy Rule>` only accepts a
// type that passes the test above; any other type is refused when the
// program is compiled. No base class is needed.
template <AssignmentPolicy Rule>
class HelpDesk final {
public:
    // `Rule rule = Rule{}`: if no rule is passed, a default-made one is used.
    explicit HelpDesk(std::vector<Agent> agents, Rule rule = Rule{})
        : agents_{std::move(agents)}, rule_{std::move(rule)} {}

    // rule_ is an object, not a pointer, so the compiler knows exactly which
    // choose() this is, and can call it directly.
    std::optional<std::string> assign(const Ticket& ticket) {
        return record_assignment(agents_, rule_.choose(ticket, agents_));
    }

private:
    std::vector<Agent> agents_;
    Rule rule_;  // held by value: no pointer, no null, no virtual call needed
};
// [/snippet:template-form]

}  // namespace tmpl
