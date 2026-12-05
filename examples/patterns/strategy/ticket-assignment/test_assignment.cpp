#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "function_form.hpp"
#include "help_desk.hpp"
#include "lld_test.hpp"
#include "rules.hpp"
#include "template_form.hpp"

namespace {
std::vector<Agent> team() {
    return {{"Asha", {"billing"}}, {"Ben", {"network"}}, {"Chen", {"billing", "network"}}};
}

const Ticket billing{1, "Invoice", "billing"};
const Ticket network{2, "Wi-Fi", "network"};
const Ticket any{3, "Login", ""};

// [snippet:broken-rule]
// A broken rule, to check that the desk refuses its choice.
// It ignores the ticket and the agents (so their parameters have no names)
// and always returns the index it was built with, even one that is out of
// range or names an unavailable agent.
class ChoosesIndex final : public AssignmentRule {
public:
    explicit ChoosesIndex(std::size_t index) : index_{index} {}
    std::optional<std::size_t> choose(const Ticket&, std::span<const Agent>) override {
        return index_;
    }

private:
    std::size_t index_;
};
// [/snippet:broken-rule]
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) fails, and
// prints both, unless they are equal; LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type. They come from the
// site's small test header, lld_test.hpp.
// team() (a helper at the top of this file) gives Asha (billing), Ben
// (network), and Chen (billing and network), at indexes 0, 1, and 2. The
// tickets `billing`, `network`, and `any` (no skill) are defined there too.
//
// Each rule is tested on its own, with plain data and no desk.
// Comparing with std::optional<std::size_t>{0} checks "chose index 0".
// Round robin: Asha first; with Ben away the turn skips to Chen; then it
// wraps back round to Asha.
LLD_TEST(round_robin_takes_turns_and_skips_unavailable_agents) {
    std::vector<Agent> agents = team();
    RoundRobin rule;
    LLD_CHECK(rule.choose(any, agents) == std::optional<std::size_t>{0});
    agents[1].available = false;
    LLD_CHECK(rule.choose(any, agents) == std::optional<std::size_t>{2});
    LLD_CHECK(rule.choose(any, agents) == std::optional<std::size_t>{0});  // wraps
}

// All at 0 tickets: Asha, the earliest, wins the tie. With Asha 2, Ben 1,
// Chen 0, Chen wins.
LLD_TEST(least_busy_prefers_fewest_tickets_then_the_earliest_agent) {
    std::vector<Agent> agents = team();
    LeastBusy rule;
    LLD_CHECK(rule.choose(any, agents) == std::optional<std::size_t>{0});
    agents[0].open_tickets = 2;
    agents[1].open_tickets = 1;
    LLD_CHECK(rule.choose(any, agents) == std::optional<std::size_t>{2});
}

// Billing: Asha (1 ticket) and Chen (0) have the skill, so Chen. Network
// with Ben and Chen away: nobody skilled is free, so anyone: Asha.
LLD_TEST(skill_match_falls_back_to_anyone_when_no_skilled_agent_is_free) {
    std::vector<Agent> agents = team();
    SkillMatch rule;
    agents[0].open_tickets = 1;
    LLD_CHECK(rule.choose(billing, agents) == std::optional<std::size_t>{2});  // Chen
    agents[1].available = false;
    agents[2].available = false;
    LLD_CHECK(rule.choose(network, agents) == std::optional<std::size_t>{0});  // Asha
}

// The desk is tested with real rules and with a broken one.
// Round robin gives the first ticket to Asha. After the switch to least
// busy, Ben (0 tickets, earlier than Chen) gets the next, and Asha keeps hers.
LLD_TEST(changing_the_rule_keeps_existing_assignments) {
    HelpDesk desk{team(), std::make_unique<RoundRobin>()};
    LLD_CHECK(desk.assign(any) == std::optional<std::string>{"Asha"});
    desk.set_rule(std::make_unique<LeastBusy>());
    LLD_CHECK(desk.assign(any) == std::optional<std::string>{"Ben"});
    LLD_CHECK_EQ(desk.agents()[0].open_tickets, 1);
    LLD_CHECK_EQ(desk.agents()[1].open_tickets, 1);
}

// Everyone offline: assign returns an empty optional instead of throwing.
LLD_TEST(a_ticket_waits_when_nobody_is_available) {
    HelpDesk desk{team(), std::make_unique<LeastBusy>()};
    for (const char* name : {"Asha", "Ben", "Chen"}) {
        desk.set_available(name, false);
    }
    LLD_CHECK(!desk.assign(any).has_value());
}

// No rule at all, an index past the end (99 with 3 agents), and an
// unavailable agent are all refused, as are resolving for an agent with
// no tickets and for a name nobody has.
LLD_TEST(the_desk_refuses_a_rule_that_breaks_the_contract) {
    // nullptr becomes an empty std::unique_ptr<AssignmentRule>.
    LLD_CHECK_THROWS(HelpDesk(team(), nullptr), std::invalid_argument);
    HelpDesk desk{team(), std::make_unique<ChoosesIndex>(99)};
    LLD_CHECK_THROWS(desk.assign(any), std::logic_error);
    desk.set_rule(std::make_unique<ChoosesIndex>(1));
    desk.set_available("Ben", false);
    LLD_CHECK_THROWS(desk.assign(any), std::logic_error);  // Ben is unavailable
    LLD_CHECK_THROWS(desk.set_rule(nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(desk.resolve("Asha"), std::logic_error);  // no open tickets
    LLD_CHECK_THROWS(desk.resolve("Dana"), std::out_of_range);
}

// The interface, std::function, and template forms, and the old switch,
// all with round robin, must name the same agent for each of four tickets
// (with this team that is Asha, Ben, Chen, then Asha again).
LLD_TEST(all_three_forms_and_the_old_switch_agree) {
    HelpDesk with_interface{team(), std::make_unique<RoundRobin>()};
    fn::HelpDesk with_function{team(), fn::round_robin()};
    tmpl::HelpDesk<RoundRobin> with_template{team()};
    before::HelpDesk with_switch{team(), before::Rule::round_robin};
    for (const Ticket& ticket : {billing, network, any, billing}) {
        const std::optional<std::string> expected = with_interface.assign(ticket);
        LLD_CHECK(with_function.assign(ticket) == expected);
        LLD_CHECK(with_template.assign(ticket) == expected);
        LLD_CHECK(with_switch.assign(ticket) == expected);
    }
    LLD_CHECK_THROWS(fn::HelpDesk(team(), nullptr), std::invalid_argument);
}

// LeastBusy and SkillMatch against the matching switch branches, over six
// tickets, so that the counts grow and the ties change along the way.
LLD_TEST(the_new_rule_classes_match_the_old_switch_branches) {
    HelpDesk least{team(), std::make_unique<LeastBusy>()};
    before::HelpDesk least_switch{team(), before::Rule::least_busy};
    HelpDesk skill{team(), std::make_unique<SkillMatch>()};
    before::HelpDesk skill_switch{team(), before::Rule::skill_match};
    for (const Ticket& ticket : {billing, network, any, billing, network, network}) {
        LLD_CHECK(least.assign(ticket) == least_switch.assign(ticket));
        LLD_CHECK(skill.assign(ticket) == skill_switch.assign(ticket));
    }
}
// [/snippet:tests]
