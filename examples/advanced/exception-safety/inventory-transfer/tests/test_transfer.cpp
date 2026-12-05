#include "recording_audit.hpp"
#include "warehouse.hpp"

#include <lld_test.hpp>

#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

using inv::Line;
using inv::Warehouse;

namespace {

struct Pair {
    Warehouse north{"North"};
    Warehouse south{"South"};
    Pair() {
        north.receive("bolt", 10);
        north.receive("nut", 4);
        south.receive("bolt", 1);
    }
};

const std::vector<Line> too_many_nuts{{"bolt", 3}, {"nut", 5}};

}  // namespace

// [snippet:noexcept-checks]
// static_assert checks a condition while the program is compiled: if it
// is false, the build fails. Each type trait below asks whether an
// operation on Warehouse is declared so that it cannot throw, with the
// standard library this build uses. The last one, with `!`, checks the
// opposite: copying is not noexcept.
// Moving a Warehouse into a new one: noexcept, because the defaulted move
// constructor moves a std::string and a std::map, and both are noexcept
// here. This is what lets a growing std::vector<Warehouse> move instead
// of copy.
static_assert(std::is_nothrow_move_constructible_v<Warehouse>);
// a = std::move(b): moves b into operator='s parameter, then swaps.
static_assert(std::is_nothrow_move_assignable_v<Warehouse>);
static_assert(std::is_nothrow_swappable_v<Warehouse>);  // the friend swap
static_assert(!std::is_nothrow_copy_constructible_v<Warehouse>);   // copying allocates
// [/snippet:noexcept-checks]

// [snippet:strong-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected, and prints both values when they differ.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
//
// Helpers defined earlier in this file and in recording_audit.hpp:
//   Pair: North with 10 bolts and 4 nuts, South with 1 bolt and no nuts.
//   too_many_nuts: 3 bolts, then 5 nuts (North has only 4).
//   RecordingAudit keeps every entry in `entries`; FailingAudit always
//   throws std::runtime_error("audit store unavailable").
// Several tests build a second Pair, `before`, set up the same way, and
// compare with it: equal afterwards means the failed call changed
// nothing.

// The success case: every count moves and exactly one record is written.
// South gets a nut entry it did not have.
LLD_TEST(send_moves_every_line_and_records_it_once) {
    Pair p;
    RecordingAudit audit;
    p.north.send(p.south, {{"bolt", 3}, {"nut", 4}}, audit);
    LLD_CHECK_EQ(p.north.count("bolt"), 7);
    LLD_CHECK_EQ(p.north.count("nut"), 0);
    LLD_CHECK_EQ(p.south.count("bolt"), 4);
    LLD_CHECK_EQ(p.south.count("nut"), 4);
    LLD_CHECK(audit.entries == std::vector<std::string>{"North -> South: 3 bolt 4 nut"});
}

// The bolts line could be met, the nuts line cannot: strong means even
// the bolts stay where they were, and nothing is recorded.
LLD_TEST(send_changes_nothing_when_a_later_line_cannot_be_met) {
    Pair p;
    const Pair before;
    RecordingAudit audit;
    LLD_CHECK_THROWS(p.north.send(p.south, too_many_nuts, audit), std::invalid_argument);
    LLD_CHECK(p.north == before.north && p.south == before.south);
    LLD_CHECK(audit.entries.empty());
}

// Every check passes, but the record cannot be written: nothing moves.
LLD_TEST(send_changes_nothing_when_the_audit_fails) {
    Pair p;
    const Pair before;
    FailingAudit audit;
    LLD_CHECK_THROWS(p.north.send(p.south, {{"bolt", 3}}, audit), std::runtime_error);
    LLD_CHECK(p.north == before.north && p.south == before.south);
}

// Two lines of 3 nuts each are checked as 6, more than North's 4. Checked
// one at a time, each would pass.
LLD_TEST(send_adds_up_lines_for_the_same_item_before_checking) {
    Pair p;
    const Pair before;
    RecordingAudit audit;
    LLD_CHECK_THROWS(p.north.send(p.south, {{"nut", 3}, {"nut", 3}}, audit), std::invalid_argument);
    LLD_CHECK(p.north == before.north && p.south == before.south);
}

// South is given the largest int number of nuts, so adding even one more
// would overflow: send must refuse before changing North. The last two
// checks show that a quantity of 0 and a send to the same warehouse are
// refused too.
LLD_TEST(send_refuses_a_count_that_would_not_fit) {
    Pair p;
    p.south.receive("nut", std::numeric_limits<int>::max());
    const Warehouse north_before = p.north;
    RecordingAudit audit;
    LLD_CHECK_THROWS(p.north.send(p.south, {{"nut", 1}}, audit), std::overflow_error);
    LLD_CHECK(p.north == north_before);
    LLD_CHECK_THROWS(p.north.send(p.south, {{"nut", 0}}, audit), std::invalid_argument);
    LLD_CHECK_THROWS(p.north.send(p.north, {{"nut", 1}}, audit), std::invalid_argument);
}

// The copy-and-swap version: a failed line and a failed audit both leave
// the real warehouses as they were, and a call that succeeds does move
// the bolts (South goes from 1 to 4).
LLD_TEST(send_by_copy_changes_nothing_when_anything_fails) {
    Pair p;
    const Pair before;
    RecordingAudit recording;
    FailingAudit failing;
    LLD_CHECK_THROWS(p.north.send_by_copy(p.south, too_many_nuts, recording), std::invalid_argument);
    LLD_CHECK_THROWS(p.north.send_by_copy(p.south, {{"bolt", 3}}, failing), std::runtime_error);
    LLD_CHECK(p.north == before.north && p.south == before.south);
    p.north.send_by_copy(p.south, {{"bolt", 3}}, recording);
    LLD_CHECK_EQ(p.south.count("bolt"), 4);
}
// [/snippet:strong-tests]

// [snippet:basic-tests]
// What the basic guarantee does and does not promise. The nuts line
// fails after the bolts have moved: the change stays (not strong), but
// the total is still 10 + 4 + 1 = 15 (valid), and nothing was recorded.
LLD_TEST(line_by_line_leaves_earlier_lines_moved_but_keeps_the_total) {
    Pair p;
    RecordingAudit audit;
    LLD_CHECK_THROWS(p.north.send_line_by_line(p.south, too_many_nuts, audit), std::invalid_argument);
    LLD_CHECK_EQ(p.north.count("bolt"), 7);   // the first line moved
    LLD_CHECK_EQ(p.south.count("bolt"), 4);
    LLD_CHECK_EQ(p.north.total() + p.south.total(), 15);
    LLD_CHECK(audit.entries.empty());   // and nobody recorded it
}
// [/snippet:basic-tests]

LLD_TEST(copy_and_swap_assignment_copies_both_members) {
    Pair p;
    p.south = p.north;
    LLD_CHECK(p.south == p.north);
    Warehouse moved("Empty");
    moved = std::move(p.south);
    LLD_CHECK_EQ(moved.name(), std::string("North"));
    LLD_CHECK_EQ(moved.count("nut"), 4);
}
