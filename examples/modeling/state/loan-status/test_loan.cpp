// MOD-10 tests: every cell of the state/event table, then each guard at its
// edge, then the actions.
#include "flags.hpp"
#include "loan.hpp"

#include <lld_test.hpp>

#include <array>

using namespace lld::modeling::state;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false, and LLD_CHECK_EQ(actual, expected) records a
// failure unless the two are equal, printing both. They come from the
// site's small test header, lld_test.hpp.

// namespace { ... } with no name keeps these helpers private to this file.
namespace {

constexpr int due = 20;  // every test loan is due on day 20

// Builds a loan in the given state, using only the public events.
// overdue: the end of day 21, one day late. lost: reported lost. returned:
// given back on the due day (no fine). Each event's result is not needed
// here, so static_cast<void> marks it as ignored on purpose.
Loan loan_in(LoanStatus status) {
    Loan loan(due);
    switch (status) {
        case LoanStatus::on_loan: break;
        case LoanStatus::overdue: static_cast<void>(loan.end_of_day(due + 1)); break;
        case LoanStatus::lost: static_cast<void>(loan.report_lost()); break;
        case LoanStatus::returned: static_cast<void>(loan.give_back(due)); break;
    }
    return loan;
}

// All four states, to loop over. std::array works out its element type and
// size (LoanStatus, 4) from the values.
constexpr std::array all_states{LoanStatus::on_loan, LoanStatus::overdue, LoanStatus::lost,
                                LoanStatus::returned};

}  // namespace

// The helper itself is checked first, since every later test relies on it.
LLD_TEST(loan_in_builds_each_state) {
    for (const LoanStatus status : all_states) LLD_CHECK(loan_in(status).status() == status);
}

namespace {

// Applies one event to a fresh loan in `from`. Checks whether it was
// accepted and, if it was refused, that nothing changed.
// `template <typename Event>` lets `event` be any callable thing; here each
// caller passes a lambda that takes a Loan& and returns the event's bool.
// A fresh loan per call means one check cannot affect the next.
template <typename Event>
void check_event(LoanStatus from, Event event, bool should_accept) {
    Loan loan = loan_in(from);
    const Loan before = loan;  // a copy, to compare with after the event
    LLD_CHECK_EQ(event(loan), should_accept);
    if (!should_accept) {
        LLD_CHECK(loan.status() == before.status());
        LLD_CHECK_EQ(loan.due_day(), before.due_day());
        LLD_CHECK_EQ(loan.renewals(), before.renewals());
        LLD_CHECK_EQ(loan.fine_cents(), before.fine_cents());
    }
}

}  // namespace

// The whole state table as data: one Row per state, saying which of the four
// events that state accepts. The loop sends every event to a fresh loan in
// every state: 4 x 4 = 16 checks. Days are due + 30 (day 50), well past the
// due day, so end_of_day's guard passes for a loan that is on loan.
LLD_TEST(every_event_in_every_state) {
    struct Row {
        LoanStatus from;
        bool renew, end_of_day, report_lost, give_back;  // accepted?
    };
    const std::array table{
        Row{LoanStatus::on_loan, true, true, true, true},
        Row{LoanStatus::overdue, false, false, true, true},
        Row{LoanStatus::lost, false, false, false, true},
        Row{LoanStatus::returned, false, false, false, false},
    };
    for (const Row& row : table) {
        // Each lambda, such as [](Loan& l) { return l.renew(); }, is "send
        // this event to loan l". It captures nothing (`[]`).
        check_event(row.from, [](Loan& l) { return l.renew(); }, row.renew);
        check_event(row.from, [](Loan& l) { return l.end_of_day(due + 30); }, row.end_of_day);
        check_event(row.from, [](Loan& l) { return l.report_lost(); }, row.report_lost);
        check_event(row.from, [](Loan& l) { return l.give_back(due + 30); }, row.give_back);
    }
}

// Where accepted events lead: overdue -> lost on a lost report, and give
// back from each of the three states that allow it ends in returned.
LLD_TEST(each_transition_reaches_the_right_state) {
    Loan overdue = loan_in(LoanStatus::overdue);
    LLD_CHECK(overdue.report_lost());
    LLD_CHECK(overdue.status() == LoanStatus::lost);
    // The braces make a temporary list of three states for the loop.
    for (const LoanStatus from : {LoanStatus::on_loan, LoanStatus::overdue, LoanStatus::lost}) {
        Loan loan = loan_in(from);
        LLD_CHECK(loan.give_back(due));
        LLD_CHECK(loan.status() == LoanStatus::returned);
    }
}
// [/snippet:tests]

LLD_TEST(guards_at_their_edges) {
    Loan loan(due);
    LLD_CHECK(!loan.end_of_day(due));  // on the due day: not late yet
    LLD_CHECK(loan.status() == LoanStatus::on_loan);
    LLD_CHECK(loan.renew());
    LLD_CHECK(loan.renew());
    LLD_CHECK(!loan.renew());  // max_renewals reached
    LLD_CHECK_EQ(loan.renewals(), 2);
    LLD_CHECK_EQ(loan.due_day(), due + 2 * Loan::renewal_days);
    LLD_CHECK(loan.end_of_day(loan.due_day() + 1));
    LLD_CHECK(loan.status() == LoanStatus::overdue);
}

LLD_TEST(fines_follow_the_dates) {
    Loan on_time = loan_in(LoanStatus::on_loan);
    LLD_CHECK(on_time.give_back(due));
    LLD_CHECK_EQ(on_time.fine_cents(), std::int64_t{0});

    Loan late_never_marked(due);  // end_of_day was never called
    LLD_CHECK(late_never_marked.give_back(due + 3));
    LLD_CHECK_EQ(late_never_marked.fine_cents(), 3 * Loan::fine_per_day_cents);

    Loan lost = loan_in(LoanStatus::lost);
    LLD_CHECK(lost.give_back(due + 10));
    LLD_CHECK_EQ(lost.fine_cents(), 10 * Loan::fine_per_day_cents);
}

LLD_TEST(flags_allow_states_the_diagram_does_not_have) {
    LoanFlags flags;
    flags.lost = true;
    flags.returned = true;  // lost and returned at once: compiles, means nothing
    LLD_CHECK(flags.lost && flags.returned);
}
