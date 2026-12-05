#include "function_form.hpp"

#include <stdexcept>
#include <utility>

namespace fn {

namespace {
ChooseAgent checked(ChooseAgent choose) {
    if (!choose) {
        throw std::invalid_argument{"a help desk needs an assignment rule"};
    }
    return choose;
}
}  // namespace

// [snippet:function-form-impl]
// Returns a lambda with its own turn counter. Three pieces of lambda syntax:
// - `[next = std::size_t{0}]` creates a variable `next`, starting at 0,
//   that lives inside the lambda object and is kept between calls.
// - `mutable` lets the lambda's body change `next` (by default it cannot
//   change what it captured).
// - `-> std::optional<std::size_t>` states the return type. Without it, the
//   two returns below (a std::size_t and std::nullopt) would not agree.
// The body is the same round-robin loop as RoundRobin::choose.
ChooseAgent round_robin() {
    return [next = std::size_t{0}](const Ticket&,
                                   std::span<const Agent> agents) mutable
           -> std::optional<std::size_t> {
        for (std::size_t step = 0; step < agents.size(); ++step) {
            const std::size_t i = (next + step) % agents.size();
            if (agents[i].available) {
                next = (i + 1) % agents.size();
                return i;
            }
        }
        return std::nullopt;
    };
}

// A lambda that captures nothing and just calls the shared helper. Its
// return type is deduced from least_busy: std::optional<std::size_t>.
ChooseAgent least_busy_rule() {
    return [](const Ticket&, std::span<const Agent> agents) { return least_busy(agents); };
}

// checked() (earlier in this file, not shown) throws std::invalid_argument
// if `choose` is empty, so choose_ never is.
HelpDesk::HelpDesk(std::vector<Agent> agents, ChooseAgent choose)
    : agents_{std::move(agents)}, choose_{checked(std::move(choose))} {}

// choose_(...) calls whatever callable the std::function holds.
std::optional<std::string> HelpDesk::assign(const Ticket& ticket) {
    return record_assignment(agents_, choose_(ticket, agents_));
}
// [/snippet:function-form-impl]

void HelpDesk::set_rule(ChooseAgent choose) {
    choose_ = checked(std::move(choose));
}

}  // namespace fn
