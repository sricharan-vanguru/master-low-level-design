// Step 1: lending, renewing, returning, one hold per title, and fines.
// Tests are named after the acceptance criteria on the CS-03 page.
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
// Names shared by every test: three members and two ISBNs.
const MemberId ana{1};
const MemberId ben{2};
const MemberId chloe{3};
const Isbn sail("9780000000001");
const Isbn moss("9780000000002");

// march(5) is 5 March 2026. `2026y / March / day{d}` is how <chrono>
// writes a calendar date; sys_days{...} turns it into a Date.
Date march(unsigned d) { return sys_days{2026y / March / std::chrono::day{d}}; }

// A library with two titles: "sail" has copies S1 and S2, "moss" has M1.
// Each test makes its own Rig, so no test can see another's changes.
// The stores are declared before `lib`, so they are built first and
// destroyed after it: the Library only refers to them.
struct Rig {
    InMemoryTitles titles;
    InMemoryCopies copies;
    InMemoryMembers members;
    Library lib{titles, copies, members};

    // Every copy is added on 1 March, with nobody waiting: all on the shelf.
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

    // Small readers that look in the stores, so a test checks what was
    // saved, not only what a function returned. .value() reads what is in
    // an optional, and throws std::bad_optional_access if it is empty, so a
    // missing record fails the test loudly instead of being read as junk.

    // The saved status of a copy. It is returned by value (copied), which
    // matters: the Copy that find returned is a temporary that is gone
    // after this line, so a reference to its status would dangle.
    CopyStatus status(const char* barcode) const {
        return copies.find(Barcode(barcode)).value().status();
    }
    // A template: rig.as<OnLoan>("S1") gives the copy's OnLoan if it is on
    // loan, and std::nullopt if it is anywhere else. State is the type
    // named in the angle brackets.
    template <typename State>
    std::optional<State> as(const char* barcode) const {
        const CopyStatus now = status(barcode);
        if (const auto* s = std::get_if<State>(&now)) return *s;
        return std::nullopt;
    }
    // What a member owes, and who (if anyone) waits for a title, as saved.
    Cents fines(MemberId id) const { return members.find(id).value().fines(); }
    std::optional<MemberId> hold(const Isbn& isbn) const { return titles.find(isbn).value().hold; }
};
// [/snippet:rig]

}  // namespace

// [snippet:check-out-tests]
// LLD_TEST(name) defines one test; the name is the acceptance criterion it
// checks (ac_1_1 is AC-1.1). LLD_CHECK(condition) records a failure if the
// condition is false, and LLD_CHECK_EQ(actual, expected) does the same for
// two values and prints both when they differ. They come from the site's
// small test header, lld_test.hpp. A test goes on after a failed check, so
// one run reports every check that failed.

// Ana borrows S1 on 2 March: it is saved as on loan to Ana, due 23 March,
// and it is her only loan.
LLD_TEST(ac_1_1_a_copy_on_the_shelf_is_lent_for_21_days) {
    Rig rig;
    LLD_CHECK(rig.lib.check_out(ana, Barcode("S1"), march(2)) == Outcome::ok);
    const std::optional<OnLoan> loan = rig.as<OnLoan>("S1");
    // `loan &&` first: if S1 were not on loan, loan->member would read an
    // empty optional. With it, the check simply fails.
    LLD_CHECK(loan && loan->member == ana);
    LLD_CHECK(loan && loan->due == march(23));
    LLD_CHECK_EQ(rig.lib.loans_of(ana).size(), std::size_t{1});
}

// A copy on loan is refused to anyone, including the member who has it.
// (check_out's result is ignored on lines that only set the scene.)
LLD_TEST(ac_1_2_a_copy_that_is_out_is_refused) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(2));
    LLD_CHECK(rig.lib.check_out(ben, Barcode("S1"), march(3)) == Outcome::on_loan);
    LLD_CHECK(rig.lib.check_out(ana, Barcode("S1"), march(3)) == Outcome::on_loan);
}

// Six more copies of moss, X1 to X6. Ana borrows five; the sixth is
// refused and stays on the shelf. `std::to_string(i)` makes "1", "2", ...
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

// Ana returns S1 21 days late (525 cents). Owing 5.25 blocks her, even for
// a copy that is out (the member's checks come first). Paying 0.25 leaves
// exactly 5.00, still blocked; paying 0.01 more leaves 4.99, allowed.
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

// M1 comes back while Ben waits, so it is set aside for him. Ben cannot
// hold again (a copy waits for him), Chloe cannot borrow it, Ben can.
LLD_TEST(ac_1_5_a_copy_set_aside_is_lent_only_to_its_member) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::ok);
    rig.lib.check_in(Barcode("M1"), march(5));
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::has_a_copy);  // set aside counts
    LLD_CHECK(rig.lib.check_out(chloe, Barcode("M1"), march(5)) == Outcome::held_for_another);
    LLD_CHECK(rig.lib.check_out(ben, Barcode("M1"), march(6)) == Outcome::ok);
}

// Member 99 and barcode Z9 do not exist: refused as values, no exception.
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
// S1 is due 22 March and comes back on 22 March: no fine, nobody waiting,
// back on the shelf, and Ana has no loans left.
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

// Three days late costs 75 cents. S2, out on 1 March and back on 30 June,
// is 100 days late: 2500 cents, capped at 1000. Ana owes the sum, 1075.
LLD_TEST(ac_3_2_late_returns_cost_0_25_a_day_up_to_10_00) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("S1"), march(1));  // due 22 March
    LLD_CHECK_EQ(rig.lib.check_in(Barcode("S1"), march(25)).fine, Cents{75});
    rig.lib.check_out(ana, Barcode("S2"), march(1));
    const CheckIn r = rig.lib.check_in(Barcode("S2"), sys_days{2026y / June / 30});
    LLD_CHECK_EQ(r.fine, Cents{1000});  // 100 days late, capped
    LLD_CHECK_EQ(rig.fines(ana), Cents{1075});
}

// Ben waits for moss. When M1 comes back on 10 March it is set aside for
// Ben until 13 March (3 days), and the title's hold is cleared.
LLD_TEST(ac_3_3_a_returned_copy_is_set_aside_for_the_member_waiting) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    const CheckIn r = rig.lib.check_in(Barcode("M1"), march(10));
    LLD_CHECK(r.set_aside_for == ben);  // optional == value: holds ben
    const std::optional<OnHoldShelf> held = rig.as<OnHoldShelf>("M1");
    LLD_CHECK(held && held->member == ben && held->until == march(13));
    LLD_CHECK(!rig.hold(moss).has_value());  // the hold has been met
}

// S1 is on the shelf, so checking it in is refused.
LLD_TEST(ac_3_4_a_copy_that_was_not_out_is_refused) {
    Rig rig;
    LLD_CHECK(rig.lib.check_in(Barcode("S1"), march(2)).outcome == Outcome::not_on_loan);
}
// [/snippet:check-in-tests]

// [snippet:hold-tests]
// A hold is refused while either copy of sail is on the shelf, and
// accepted once both are out. An unknown member is refused too.
LLD_TEST(ac_4_1_a_hold_is_placed_only_when_no_copy_is_on_the_shelf) {
    Rig rig;
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::copy_on_shelf);
    rig.lib.check_out(ana, Barcode("S1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::copy_on_shelf);  // S2 is in
    rig.lib.check_out(chloe, Barcode("S2"), march(2));
    LLD_CHECK(rig.lib.place_hold(MemberId{99}, sail) == Outcome::unknown_member);
    LLD_CHECK(rig.lib.place_hold(ben, sail) == Outcome::ok);
}

// With M1 out to Ana: Ana cannot hold what she has, Ben can, Ben cannot
// hold twice, Chloe cannot join (step 1 has room for one), and an ISBN
// that is not in the catalogue is refused.
LLD_TEST(ac_4_2_one_member_waits_per_title) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(2));
    LLD_CHECK(rig.lib.place_hold(ana, moss) == Outcome::has_a_copy);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::ok);
    LLD_CHECK(rig.lib.place_hold(ben, moss) == Outcome::already_held);
    LLD_CHECK(rig.lib.place_hold(chloe, moss) == Outcome::hold_taken);
    LLD_CHECK(rig.lib.place_hold(ben, Isbn("9780000000099")) == Outcome::unknown_title);
}

// Set aside for Ben until 13 March. The morning job on the 13th leaves it
// (the last day counts); on the 14th it moves M1 back to the shelf and
// returns its barcode, and Chloe can borrow it.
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

// Chloe places a hold while M1 is set aside for Ben (no copy is on the
// shelf, and Ben's hold was already met, so the title is free). When Ben's
// time runs out, M1 is set aside for Chloe, until 14 + 3 = 17 March.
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

// Three cancels. First, a plain hold: it is cleared, and cancelling again
// is no_hold. Second, a hold already met: the copy set aside for Ben goes
// back to the shelf. Third, the same while Chloe waits: the copy passes
// to Chloe instead.
LLD_TEST(ac_4_4_cancelling_a_hold_frees_it_and_any_copy_set_aside) {
    Rig rig;
    rig.lib.check_out(ana, Barcode("M1"), march(1));
    rig.lib.place_hold(ben, moss);
    LLD_CHECK(rig.lib.cancel_hold(ben, moss, march(2)) == Outcome::ok);
    LLD_CHECK(!rig.hold(moss).has_value());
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

// A new copy, M2, added while Ben waits for moss, goes straight to the
// hold shelf for Ben, not to the open shelf.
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
    rig.lib.add_copy(Barcode("M2"), moss, march(1));  // a fourth copy
    const std::vector<MemberId> people{ana, ben, chloe};
    const std::vector<std::string> codes{"S1", "S2", "M1", "M2"};
    // Counters that prove the days reached the interesting cases.
    int set_aside = 0;
    int fined = 0;
    int expired = 0;
    Date today = march(1);
    // Day number `d` runs 0 to 59; `today` moves on by one day with it (the
    // part after the second `;` runs at the end of every pass).
    for (std::size_t d = 0; d < 60; ++d, today += days{1}) {
        // `%` is the remainder after division. `d % 3` cycles 0, 1, 2, 0, ...
        // so the members take turns. `(d * 3) % 4` cycles 0, 3, 2, 1, so the
        // copy tried each day goes S1, M2, M1, S2, S1, ... Many of these
        // tries are refused (the copy is out, or set aside); that is fine,
        // because the checks below must hold whatever happened.
        const MemberId who = people[d % 3];
        rig.lib.check_out(who, Barcode(codes[(d * 3) % 4]), today);
        // On odd days the next member in turn asks for a hold: moss when
        // `d % 4` is 1 (days 1, 5, 9, ...), sail on the others (3, 7, 11, ...).
        if (d % 2 == 1) rig.lib.place_hold(people[(d + 1) % 3], d % 4 == 1 ? moss : sail);
        if (d % 7 == 2) {  // each copy comes back about every 28 days
            // Days 2, 9, 16, 23, ...; `(d * 7) % 4` picks M1, M2, S1, S2 in turn.
            const CheckIn r = rig.lib.check_in(Barcode(codes[(d * 7) % 4]), today);
            if (r.set_aside_for) ++set_aside;
            if (r.fine > 0) ++fined;
        }
        // Now and then a member cancels a hold on moss (days 7, 18, 29, ...).
        if (d % 11 == 7) rig.lib.cancel_hold(people[(d + 2) % 3], moss, today);
        // The morning job runs every day; count the copies it moved.
        expired += static_cast<int>(rig.lib.expire_holds(today).size());
        // Every ninth day (8, 17, 26, ...) today's member pays off everything.
        if (d % 9 == 8 && rig.fines(who) > 0) rig.lib.pay(who, rig.fines(who));

        // The invariants, checked after every day. INV-2 and INV-5 for each
        // member (5u is 5 as an unsigned number, the same kind as size()):
        for (const MemberId id : people) {
            LLD_CHECK(rig.lib.loans_of(id).size() <= 5u);
            LLD_CHECK(rig.fines(id) >= 0);
        }
        // INV-3: if anyone waits for a title, none of its copies may be on
        // the open shelf. `continue` skips a title nobody waits for.
        for (const Isbn& isbn : {sail, moss}) {
            if (!rig.hold(isbn)) continue;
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
