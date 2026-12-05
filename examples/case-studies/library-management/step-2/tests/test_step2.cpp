// Step 2: the hold queue (AC-6.1 to AC-6.5). The step 1 tests follow,
// unchanged except where step 1 allowed only one member to wait.
#include "library.hpp"
#include "lld_test.hpp"
#include "memory_store.hpp"

#include <chrono>
#include <stdexcept>
#include <string>
#include <vector>

using namespace library;
using namespace std::chrono;

namespace {

// [snippet:rig]
const MemberId ana{1};
const MemberId ben{2};
const MemberId chloe{3};
const Isbn sail("9780000000001");
const Isbn moss("9780000000002");

Date march(unsigned d) { return sys_days{2026y / March / std::chrono::day{d}}; }

// A library with two titles: "sail" has copies S1 and S2, "moss" has M1.
struct Rig {
    InMemoryTitles titles;
    InMemoryCopies copies;
    InMemoryMembers members;
    Library lib{titles, copies, members};

    Rig() {
        lib.add_title(sail, "Learning to Sail", "R. Hale");
        lib.add_title(moss, "A Field Guide to Moss", "T. Brandt");
        lib.add_copy(Barcode("S1"), sail, march(1));
        lib.add_copy(Barcode("S2"), sail, march(1));
        lib.add_copy(Barcode("M1"), moss, march(1));
        lib.add_member(ana, "Ana");
        lib.add_member(ben, "Ben");
        lib.add_member(chloe, "Chloe");
    }

    CopyStatus status(const char* barcode) const {
        return copies.find(Barcode(barcode)).value().status();
    }
    template <typename State>
    std::optional<State> as(const char* barcode) const {
        const CopyStatus now = status(barcode);
        if (const auto* s = std::get_if<State>(&now)) return *s;
        return std::nullopt;
    }
    Cents fines(MemberId id) const { return members.find(id).value().fines(); }
    std::size_t waiting(const Isbn& isbn) const { return titles.find(isbn).value().holds.size(); }
};
// [/snippet:rig]

}  // namespace

// [snippet:queue-tests]
// The same Rig as step 1 (S1 and S2 of sail, M1 of moss, all on the
// shelf), except that rig.waiting(isbn) gives the length of the title's
// queue. LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ are as in the step 1 tests.

// A second copy of moss, M2, is added, and Ana borrows both. Chloe asks
// first, then Ben. The first copy back (M2) goes to Chloe, the next (M1)
// to Ben, and the queue is then empty.
LLD_TEST(ac_6_1_members_are_served_in_the_order_they_asked) {
    Rig rig;
    rig.lib.add_copy(Barcode("M2"), moss, march(1));
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.check_out(ana, Barcode("M2"), march(1));
    rig.lib.place_hold(chloe, moss);
    rig.lib.place_hold(ben, moss);
    LLD_CHECK(rig.lib.check_in(Barcode("M2"), march(5)).set_aside_for == chloe);
    LLD_CHECK(rig.lib.check_in(Barcode("M1"), march(6)).set_aside_for == ben);
    LLD_CHECK_EQ(rig.waiting(moss), std::size_t{0});
}

// Ben then Chloe wait. Ben cannot join twice. Ben is 1st, Chloe 2nd, and
// Ana (not waiting) and an unknown ISBN both give an empty optional.
LLD_TEST(ac_6_2_a_member_waits_once_and_can_see_their_place) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.place_hold(chloe, moss);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::already_held);
    LLD_CHECK(rig.lib.hold_position(ben, moss) == std::optional<std::size_t>{1});
    LLD_CHECK(rig.lib.hold_position(chloe, moss) == std::optional<std::size_t>{2});
    LLD_CHECK(!rig.lib.hold_position(ana, moss).has_value());
    LLD_CHECK(!rig.lib.hold_position(ben, Isbn("9780000000099")).has_value());
}

// M1 is set aside for Ben until 13 March. On the 14th the morning job
// passes it to Chloe, next in the queue, until 17 March; Ben can no
// longer take it.
LLD_TEST(ac_6_3_a_copy_not_collected_goes_to_the_next_member) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.place_hold(chloe, moss);
    rig.lib.check_in(Barcode("M1"), march(10));  // Ben, until 13 March
    rig.lib.expire_holds(march(14));
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == chloe && held->until == march(17));
    LLD_CHECK(rig.lib.check_out(ben, Barcode("M1"), march(14)) == Outcome::held_for_another);
}

// M1 is set aside for Ben, who has left the queue. Ben cancels on 11
// March: the copy goes back and on to Chloe, until 11 + 3 = 14 March.
LLD_TEST(ac_6_4_cancelling_with_a_copy_set_aside_passes_it_on) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.place_hold(chloe, moss);
    rig.lib.check_in(Barcode("M1"), march(10));  // Ben
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(11)) == Outcome::ok);
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == chloe && held->until == march(14));
}

// Ben leaves the queue before any copy comes back: Chloe moves up to 1st,
// a second cancel by Ben is no_hold, and the returned copy goes to Chloe.
LLD_TEST(ac_6_5_leaving_the_queue_moves_the_others_up) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.place_hold(chloe, moss);
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(2)) == Outcome::ok);
    LLD_CHECK(rig.lib.hold_position(chloe, moss) == std::optional<std::size_t>{1});
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(2)) == Outcome::no_hold);
    LLD_CHECK(rig.lib.check_in(Barcode("M1"), march(5)).set_aside_for == chloe);
}

// Renewing is refused while the queue has anyone in it (Chloe, after Ben
// leaves), and allowed once the queue is empty.
LLD_TEST(renewing_is_refused_while_anyone_waits_and_allowed_after) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.place_hold(chloe, moss);
    rig.lib.cancel_hold(ben, moss, march(2));
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), march(3)) == Outcome::holds_waiting);
    rig.lib.cancel_hold(chloe, moss, march(3));
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), march(3)) == Outcome::ok);
}

// The HoldQueue on its own, with no Library: add refuses a duplicate,
// pop serves the front, remove fails for a member no longer in it, and
// pop on an empty queue gives an empty optional instead of failing.
LLD_TEST(the_hold_queue_keeps_its_own_rules) {
    HoldQueue queue;
    LLD_CHECK(queue.add(ben));
    LLD_CHECK(queue.add(chloe));
    LLD_CHECK(!queue.add(ben));
    LLD_CHECK_EQ(queue.size(), std::size_t{2});
    LLD_CHECK(queue.pop() == ben);
    LLD_CHECK(!queue.remove(ben));
    LLD_CHECK(queue.remove(chloe));
    LLD_CHECK(queue.empty());
    LLD_CHECK(!queue.pop().has_value());
}
// [/snippet:queue-tests]

// The step 1 tests, run against step 2.

// [snippet:check-out-tests]
LLD_TEST(ac_1_1_a_copy_on_the_shelf_is_lent_for_21_days) {
    Rig rig;
    LLD_CHECK(rig.lib.check_out(ana, Barcode("S1"), march(2)) == Outcome::ok);
    const std::optional<OnLoan> loan = rig.as<OnLoan>("S1");
    LLD_CHECK(loan && loan->member == ana);
    LLD_CHECK(loan && loan->due == march(23));
    LLD_CHECK_EQ(rig.lib.loans_of(ana).size(), std::size_t{1});
}

LLD_TEST(ac_1_2_a_copy_that_is_out_is_refused) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(2));
    LLD_CHECK(rig.lib.check_out(ben, Barcode("S1"), march(3)) == Outcome::on_loan);
    LLD_CHECK(rig.lib.check_out(ana, Barcode("S1"), march(3)) == Outcome::on_loan);
}

LLD_TEST(ac_1_3_the_sixth_loan_is_refused) {
    Rig rig;
    for (int i = 1; i <= 6; ++i) {
        rig.lib.add_copy(Barcode("X" + std::to_string(i)), moss, march(1));
    }
    for (int i = 1; i <= 5; ++i) {
        LLD_CHECK(rig.lib.check_out(ana, Barcode("X" + std::to_string(i)), march(2)) ==
                  Outcome::ok);
    }
    LLD_CHECK(rig.lib.check_out(ana, Barcode("X6"), march(2)) == Outcome::loan_limit);
    LLD_CHECK(std::holds_alternative<OnShelf>(rig.status("X6")));
}

LLD_TEST(ac_1_4_owing_5_00_stops_borrowing_until_paid_below_it) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));  // due 22 March
    rig.lib.check_in(Barcode("S1"), sys_days{2026y / April / 12});  // 21 days late
    LLD_CHECK_EQ(rig.fines(ana), Cents{525});
    LLD_CHECK(rig.lib.check_out(ana, Barcode("M1"), march(30)) == Outcome::fines_owed);
    rig.lib.check_out(ben, Barcode("S2"), march(30));
    // The member's checks come first, so a copy that is out still says fines_owed.
    LLD_CHECK(rig.lib.check_out(ana, Barcode("S2"), march(30)) == Outcome::fines_owed);
    LLD_CHECK(rig.lib.pay(ana, 25) == Outcome::ok);  // owes 5.00: still blocked
    LLD_CHECK(rig.lib.check_out(ana, Barcode("M1"), march(30)) == Outcome::fines_owed);
    LLD_CHECK(rig.lib.pay(ana, 1) == Outcome::ok);  // owes 4.99
    LLD_CHECK(rig.lib.check_out(ana, Barcode("M1"), march(30)) == Outcome::ok);
}

LLD_TEST(ac_1_5_a_copy_set_aside_is_lent_only_to_its_member) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::ok);
    rig.lib.check_in(Barcode("M1"), march(5));
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::has_a_copy);  // set aside counts
    LLD_CHECK(rig.lib.check_out(chloe, Barcode("M1"), march(5)) == Outcome::held_for_another);
    LLD_CHECK(rig.lib.check_out(ben, Barcode("M1"), march(6)) == Outcome::ok);
}

LLD_TEST(ac_1_6_unknown_members_and_copies_are_refused) {
    Rig rig;
    LLD_CHECK(rig.lib.check_out(MemberId{99}, Barcode("S1"), march(2)) ==
              Outcome::unknown_member);
    LLD_CHECK(rig.lib.check_out(ana, Barcode("Z9"), march(2)) == Outcome::unknown_copy);
    LLD_CHECK(rig.lib.check_in(Barcode("Z9"), march(2)).outcome == Outcome::unknown_copy);
}
// [/snippet:check-out-tests]

// [snippet:renew-tests]
LLD_TEST(ac_2_1_renewing_runs_21_days_from_today_at_most_twice) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));  // due 22 March
    LLD_CHECK(rig.lib.renew(ana, Barcode("S1"), march(20)) == Outcome::ok);
    LLD_CHECK(std::get<OnLoan>(rig.status("S1")).due == sys_days{2026y / April / 10});
    LLD_CHECK(rig.lib.renew(ana, Barcode("S1"), sys_days{2026y / April / 10}) == Outcome::ok);
    LLD_CHECK(rig.lib.renew(ana, Barcode("S1"), sys_days{2026y / April / 11}) ==
              Outcome::renewal_limit);
}

LLD_TEST(ac_2_2_renewing_is_refused_when_overdue_held_or_not_yours) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));  // due 22 March
    LLD_CHECK(rig.lib.renew(ben, Barcode("M1"), march(10)) == Outcome::not_your_loan);
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), march(23)) == Outcome::overdue);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::ok);
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), march(10)) == Outcome::holds_waiting);
    LLD_CHECK(std::get<OnLoan>(rig.status("M1")).due == march(22));  // unchanged
}
LLD_TEST(ac_2_2_renewing_is_refused_while_fines_block_borrowing) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));   // due 22 March
    rig.lib.check_out(ana, Barcode("M1"), march(22));  // due 12 April
    rig.lib.check_in(Barcode("S1"), sys_days{2026y / April / 11});  // 20 days late: 5.00
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), sys_days{2026y / April / 11}) == Outcome::fines_owed);
    LLD_CHECK(rig.lib.pay(ana, 1) == Outcome::ok);  // owes 4.99
    LLD_CHECK(rig.lib.renew(ana, Barcode("M1"), sys_days{2026y / April / 11}) == Outcome::ok);
}
// [/snippet:renew-tests]

// [snippet:check-in-tests]
LLD_TEST(ac_3_1_a_copy_back_on_time_costs_nothing) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));
    const CheckIn r = rig.lib.check_in(Barcode("S1"), march(22));  // the due date itself
    LLD_CHECK(r.outcome == Outcome::ok);
    LLD_CHECK_EQ(r.fine, Cents{0});
    LLD_CHECK(!r.set_aside_for.has_value());
    LLD_CHECK(std::holds_alternative<OnShelf>(rig.status("S1")));
    LLD_CHECK(rig.lib.loans_of(ana).empty());
}

LLD_TEST(ac_3_2_late_returns_cost_0_25_a_day_up_to_10_00) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));  // due 22 March
    LLD_CHECK_EQ(rig.lib.check_in(Barcode("S1"), march(25)).fine, Cents{75});
    rig.lib.check_out(ana, Barcode("S2"), march(1));
    const CheckIn r = rig.lib.check_in(Barcode("S2"), sys_days{2026y / June / 30});
    LLD_CHECK_EQ(r.fine, Cents{1000});  // 100 days late, capped
    LLD_CHECK_EQ(rig.fines(ana), Cents{1075});
}

LLD_TEST(ac_3_3_a_returned_copy_is_set_aside_for_the_member_waiting) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    const CheckIn r = rig.lib.check_in(Barcode("M1"), march(10));
    LLD_CHECK(r.set_aside_for == ben);
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == ben && held->until == march(13));
    LLD_CHECK_EQ(rig.waiting(moss), std::size_t{0});  // the hold has been met
}

LLD_TEST(ac_3_4_a_copy_that_was_not_out_is_refused) {
    Rig rig;
    LLD_CHECK(rig.lib.check_in(Barcode("S1"), march(2)).outcome == Outcome::not_on_loan);
}
// [/snippet:check-in-tests]

// [snippet:hold-tests]
LLD_TEST(ac_4_1_a_hold_is_placed_only_when_no_copy_is_on_the_shelf) {
    Rig rig;
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::copy_on_shelf);
    rig.lib.check_out(ana, Barcode("S1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::copy_on_shelf);  // S2 is in
    rig.lib.check_out(chloe, Barcode("S2"), march(2));
    LLD_CHECK(rig.lib.place_hold(MemberId{99}, sail) == Outcome::unknown_member);
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::ok);
}

// Step 1's AC-4.2 allowed one member per title; AC-6.2 replaces it.
LLD_TEST(ac_4_2_a_member_with_a_copy_or_a_hold_cannot_hold_again) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ana, moss) == Outcome::has_a_copy);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::ok);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::already_held);
    LLD_CHECK(rig.lib.place_hold(chloe, moss) == Outcome::ok);  // step 1: hold_taken
    LLD_CHECK(rig.lib.place_hold(ben, Isbn("9780000000099")) == Outcome::unknown_title);
}

LLD_TEST(ac_4_3_a_copy_not_collected_in_time_goes_back_the_next_morning) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.check_in(Barcode("M1"), march(10));  // set aside until 13 March
    LLD_CHECK(rig.lib.expire_holds(march(13)).empty());
    const std::vector<Barcode> moved = rig.lib.expire_holds(march(14));
    LLD_CHECK(moved == std::vector<Barcode>{Barcode("M1")});
    LLD_CHECK(std::holds_alternative<OnShelf>(rig.status("M1")));
    LLD_CHECK(rig.lib.check_out(chloe, Barcode("M1"), march(14)) == Outcome::ok);
}

LLD_TEST(ac_4_3_an_expired_copy_goes_to_a_member_who_held_it_since) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.check_in(Barcode("M1"), march(10));  // set aside for Ben
    LLD_CHECK(rig.lib.place_hold(chloe, moss) == Outcome::ok);  // no copy on the shelf
    rig.lib.expire_holds(march(14));
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == chloe && held->until == march(17));
}

LLD_TEST(ac_4_4_cancelling_a_hold_frees_it_and_any_copy_set_aside) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(2)) == Outcome::ok);
    LLD_CHECK_EQ(rig.waiting(moss), std::size_t{0});
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(2)) == Outcome::no_hold);

    rig.lib.place_hold(ben, moss);
    rig.lib.check_in(Barcode("M1"), march(10));  // set aside for Ben
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(11)) == Outcome::ok);
    LLD_CHECK(std::holds_alternative<OnShelf>(rig.status("M1")));

    rig.lib.check_out(ana, Barcode("M1"), march(12));
    rig.lib.place_hold(ben, moss);
    rig.lib.check_in(Barcode("M1"), march(13));  // set aside for Ben again
    LLD_CHECK(rig.lib.place_hold(chloe, moss) == Outcome::ok);  // Ben's hold was met
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(14)) == Outcome::ok);
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == chloe && held->until == march(17));  // passed on
}

LLD_TEST(ac_4_5_a_new_copy_of_a_held_title_goes_to_the_member_waiting) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    rig.lib.add_copy(Barcode("M2"), moss, march(4));
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M2");
    LLD_CHECK(held && held->member == ben && held->until == march(7));
}
// [/snippet:hold-tests]

// [snippet:fine-tests]
LLD_TEST(ac_5_1_paying_reduces_fines_and_bad_amounts_are_refused) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));
    rig.lib.check_in(Barcode("S1"), march(26));  // 4 days late: 1.00
    LLD_CHECK(rig.lib.pay(ana, 0) == Outcome::bad_amount);
    LLD_CHECK(rig.lib.pay(ana, 101) == Outcome::bad_amount);
    LLD_CHECK(rig.lib.pay(ana, 100) == Outcome::ok);
    LLD_CHECK_EQ(rig.fines(ana), Cents{0});
    LLD_CHECK(rig.lib.pay(MemberId{99}, 100) == Outcome::unknown_member);
}

LLD_TEST(setup_mistakes_are_exceptions) {
    Rig rig;
    LLD_CHECK_THROWS(rig.lib.add_title(sail, "Again", "R. Hale"), std::invalid_argument);
    LLD_CHECK_THROWS(rig.lib.add_copy(Barcode("S1"), sail, march(2)), std::invalid_argument);
    LLD_CHECK_THROWS(rig.lib.add_copy(Barcode("Q1"), Isbn("9780000000099"), march(2)),
                     std::invalid_argument);
    LLD_CHECK_THROWS(rig.lib.add_member(ana, "Ana again"), std::invalid_argument);
    LLD_CHECK_THROWS(Isbn("978-0000000001"), std::invalid_argument);
    LLD_CHECK_THROWS(Barcode(""), std::invalid_argument);
}

LLD_TEST(a_copy_refuses_a_change_from_the_wrong_status) {
    Copy copy(Barcode("C1"), sail);
    LLD_CHECK_THROWS(copy.take_back(), std::logic_error);
    LLD_CHECK_THROWS(copy.reshelve(), std::logic_error);
    copy.set_aside(ben, march(3));
    LLD_CHECK_THROWS(copy.lend(ana, march(20)), std::logic_error);
    copy.lend(ben, march(20));
    LLD_CHECK_THROWS(copy.set_aside(ana, march(3)), std::logic_error);
}
// [/snippet:fine-tests]

// [snippet:invariant-test]
// Sixty days of borrowing, returning, holds, and the morning job, with
// three members and four copies, so that copies run out, holds are
// placed and met, and some returns are late. After each day: no one has
// more than five loans (INV-2), no title with a member waiting has a
// copy on the shelf (INV-3), and no one owes a negative amount (INV-5).
LLD_TEST(inv_2_3_and_5_hold_through_sixty_days) {
    Rig rig;
    rig.lib.add_copy(Barcode("M2"), moss, march(1));
    const std::vector<MemberId> people{ana, ben, chloe};
    const std::vector<std::string> codes{"S1", "S2", "M1", "M2"};
    int set_aside = 0;
    int fined = 0;
    int expired = 0;
    Date today = march(1);
    for (std::size_t d = 0; d < 60; ++d, today += days{1}) {
        const MemberId who = people[d % 3];
        rig.lib.check_out(who, Barcode(codes[(d * 3) % 4]), today);
        if (d % 2 == 1) rig.lib.place_hold(people[(d + 1) % 3], d % 4 == 1 ? moss : sail);
        if (d % 7 == 2) {  // each copy comes back about every 28 days
            const CheckIn r = rig.lib.check_in(Barcode(codes[(d * 7) % 4]), today);
            if (r.set_aside_for) ++set_aside;
            if (r.fine > 0) ++fined;
        }
        if (d % 11 == 7) rig.lib.cancel_hold(people[(d + 2) % 3], moss, today);
        expired += static_cast<int>(rig.lib.expire_holds(today).size());
        if (d % 9 == 8 && rig.fines(who) > 0) rig.lib.pay(who, rig.fines(who));

        for (const MemberId id : people) {
            LLD_CHECK(rig.lib.loans_of(id).size() <= 5u);
            LLD_CHECK(rig.fines(id) >= 0);
        }
        for (const Isbn& isbn : {sail, moss}) {
            if (rig.waiting(isbn) == 0) continue;
            for (const Copy& c : rig.copies.copies_of(isbn)) {
                LLD_CHECK(!std::holds_alternative<OnShelf>(c.status()));
            }
        }
    }
    // The days really reach set-asides, fines, and expiry (4, 3, and 4
    // when this was written); a mix that never did would check little.
    LLD_CHECK(set_aside > 0 && fined > 0 && expired > 0);
}
// [/snippet:invariant-test]
