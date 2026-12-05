#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "before.hpp"
#include "desk.hpp"
#include "handlers.hpp"
#include "lld_test.hpp"
#include "rule_desk.hpp"

namespace {
Ticket billing(int refund_cents) {
    return {10, Category::billing, Severity::low, "refund", refund_cents};
}

std::unique_ptr<Handler> standard_chain() {
    auto chain = std::make_unique<FaqBot>(std::map<std::string, std::string>{{"password reset", "help/reset-password"}});
    chain->then(std::make_unique<BillingAgent>(50'00))
        .then(std::make_unique<Engineer>())
        .then(std::make_unique<Manager>(500'00));
    return chain;
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure, printing both values, if they are not equal. They come
// from the site's small test header, lld_test.hpp. billing(cents) is a
// helper earlier in this file (not shown): a low-severity billing ticket,
// topic "refund", asking for that many cents back.
// std::string{"..."} makes the expected value a std::string, so the
// comparison is between two strings, not a string and a char pointer.
LLD_TEST(before_routes_in_one_fixed_order) {
    // $19.99 is within the agent's $50.00 limit; $120.00 is not, but is
    // within the manager's $500.00, so it goes one level further.
    LLD_CHECK_EQ(before::route(billing(1999), before::Levels{}).handled_by, std::string{"billing agent"});
    LLD_CHECK_EQ(before::route(billing(12000), before::Levels{}).handled_by, std::string{"manager"});
    // Levels can be switched off, but not reordered or added without
    // editing route().
    // With the engineer off, a high-severity bug matches no other level
    // (only critical tickets go to the manager), so it reaches triage.
    before::Levels no_engineer;
    no_engineer.engineer = false;
    const Ticket bug{11, Category::technical, Severity::high, "export fails", 0};
    LLD_CHECK_EQ(before::route(bug, no_engineer).handled_by, std::string{"triage queue"});
}
// [/snippet:before-tests]

// [snippet:tests]
// standard_chain() is a helper earlier in this file (not shown) that builds
// the same chain as main: bot -> billing agent ($50.00) -> engineer ->
// manager ($500.00), and returns it as a std::unique_ptr<Handler>.

// Checked when the file is compiled, not when the tests run: the build
// fails if Handler ever becomes copyable.
static_assert(!std::is_copy_constructible_v<Handler>);

// The agent's limit, at the edge: $19.99 and exactly $50.00 are the
// agent's (its test is `>`, so the limit itself is allowed); one cent more
// and the agent passes it on, and the manager is the next that takes it.
LLD_TEST(the_first_handler_that_can_resolve_a_ticket_resolves_it) {
    SupportDesk desk{standard_chain()};
    LLD_CHECK_EQ(desk.route(billing(1999)).handled_by, std::string{"billing agent"});
    LLD_CHECK_EQ(desk.route(billing(5000)).handled_by, std::string{"billing agent"});
    LLD_CHECK_EQ(desk.route(billing(5001)).handled_by, std::string{"manager"});
}

// $900.00 is over every limit, so every handler declines; the desk turns
// "nothing" into the triage queue and counts it once.
LLD_TEST(a_ticket_no_handler_takes_goes_to_triage_and_is_counted) {
    SupportDesk desk{standard_chain()};
    const Resolution resolution = desk.route(billing(900'00));
    LLD_CHECK_EQ(resolution.handled_by, std::string{"triage queue"});
    LLD_CHECK_EQ(desk.unhandled(), 1);
}

// A chain of one: just a manager. A billing question with no refund
// (0 cents) is not the manager's, so it reaches triage; a $1.00 refund is.
LLD_TEST(a_manager_does_not_answer_plain_billing_questions) {
    auto chain = std::make_unique<Manager>(500'00);
    SupportDesk desk{std::move(chain)};
    LLD_CHECK_EQ(desk.route(billing(0)).handled_by, std::string{"triage queue"});
    LLD_CHECK_EQ(desk.route(billing(100)).handled_by, std::string{"manager"});
}

// The same two handler classes in the other order: manager -> agent. A
// $19.99 refund, which the agent would take, now goes to the manager,
// because the manager is asked first and takes any refund up to $500.00.
LLD_TEST(the_order_of_the_chain_decides_who_resolves) {
    auto manager_first = std::make_unique<Manager>(500'00);
    manager_first->then(std::make_unique<BillingAgent>(50'00));
    SupportDesk desk{std::move(manager_first)};
    LLD_CHECK_EQ(desk.route(billing(1999)).handled_by, std::string{"manager"});
}

// Every refusal in the design. LLD_CHECK_THROWS(expression, type) runs the
// expression and records a failure unless it throws that type of exception
// (or a type derived from it).
LLD_TEST(a_chain_cannot_be_relinked_or_given_a_null_link) {
    // A handler can live on the stack too; this one gets one link, to a
    // manager with a limit of 0 (allowed: only a negative limit throws).
    Engineer engineer;
    engineer.then(std::make_unique<Manager>(0));
    // A second link is refused with std::logic_error, because replacing
    // next_ would destroy the first manager.
    LLD_CHECK_THROWS(engineer.then(std::make_unique<Manager>(0)), std::logic_error);
    // then() checks for null before "already linked", so this is
    // std::invalid_argument even though `engineer` is linked. (A check for
    // std::logic_error would accept it too, because std::invalid_argument
    // derives from std::logic_error.)
    LLD_CHECK_THROWS(engineer.then(nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(SupportDesk{nullptr}, std::invalid_argument);  // no first handler
    LLD_CHECK_THROWS(BillingAgent{-1}, std::invalid_argument);      // a negative limit
}

// The alternative gives the same answer, in both who and what, for each of
// the six sample tickets, and refuses an empty rule: Rule{} is a
// std::function that holds nothing.
LLD_TEST(the_rule_list_routes_like_the_chain) {
    SupportDesk desk{standard_chain()};
    RuleDesk rules = make_standard_rule_desk();
    for (const Ticket& ticket : sample_tickets()) {
        const Resolution from_chain = desk.route(ticket);
        const Resolution from_rules = rules.route(ticket);
        LLD_CHECK_EQ(from_rules.handled_by, from_chain.handled_by);
        LLD_CHECK_EQ(from_rules.action, from_chain.action);
    }
    LLD_CHECK_THROWS(rules.add(Rule{}), std::invalid_argument);
}
// [/snippet:tests]
