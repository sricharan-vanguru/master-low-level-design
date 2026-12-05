// A month at one branch: loans, a renewal refused because someone is
// waiting, a late return that sets the copy aside, a hold not collected,
// fines that stop borrowing, and the renewal limit.
#include "library.hpp"
#include "memory_store.hpp"

#include <iostream>
#include <string>

using namespace library;
using namespace std::chrono;

namespace {

std::string describe(Outcome outcome) {
    switch (outcome) {
        case Outcome::ok:
            return "ok";
        case Outcome::unknown_member:
            return "no such member";
        case Outcome::unknown_copy:
            return "no such copy";
        case Outcome::unknown_title:
            return "no such title";
        case Outcome::fines_owed:
            return "refused, fines owed";
        case Outcome::loan_limit:
            return "refused, loan limit reached";
        case Outcome::on_loan:
            return "refused, that copy is out";
        case Outcome::held_for_another:
            return "refused, set aside for another member";
        case Outcome::not_your_loan:
            return "refused, not on loan to this member";
        case Outcome::overdue:
            return "refused, overdue: bring it back first";
        case Outcome::renewal_limit:
            return "refused, renewed the most times allowed";
        case Outcome::holds_waiting:
            return "refused, another member is waiting";
        case Outcome::not_on_loan:
            return "refused, that copy was not out";
        case Outcome::copy_on_shelf:
            return "refused, a copy is on the shelf";
        case Outcome::has_a_copy:
            return "refused, the member has a copy";
        case Outcome::already_held:
            return "refused, already waiting";
        case Outcome::hold_taken:
            return "refused, another member is already waiting";
        case Outcome::no_hold:
            return "refused, no hold to cancel";
        case Outcome::bad_amount:
            return "refused, bad amount";
    }
    return "?";
}

Date on(month m, unsigned d) { return sys_days{2026y / m / std::chrono::day{d}}; }

void say(Date today, const std::string& what, Outcome outcome) {
    std::cout << format_date(today) << "  " << what << " -> " << describe(outcome) << '\n';
}

}  // namespace

// [snippet:demo]
// The month from the page, played in order. Each line of output comes from
// say(date, what, outcome), a helper above this part of the file that
// prints "date  what -> outcome in words"; on(March, 2) makes the Date
// 2 March 2026. The expected output is shown below this code.
int main() {
    // The three stores are declared before `lib`, so they are created first
    // and destroyed last: the Library keeps references to them (it does not
    // own them), and they must outlive it.
    InMemoryTitles titles;
    InMemoryCopies copies;
    InMemoryMembers members;
    Library lib(titles, copies, members);  // no Policy given: the defaults

    const Isbn sail("9780000000001");
    const Isbn moss("9780000000002");
    const MemberId ana{1};
    const MemberId ben{2};
    const MemberId chloe{3};
    lib.add_title(sail, "Learning to Sail", "R. Hale");
    lib.add_title(moss, "A Field Guide to Moss", "T. Brandt");
    lib.add_copy(Barcode("S1"), sail, on(March, 1));
    lib.add_copy(Barcode("S2"), sail, on(March, 1));
    lib.add_copy(Barcode("M1"), moss, on(March, 1));
    lib.add_member(ana, "Ana");
    lib.add_member(ben, "Ben");
    lib.add_member(chloe, "Chloe");

    // Staff setup: two titles, three copies, three members. Moss has one
    // copy, M1, so a second reader must wait for it.
    std::cout << "-- loans and a hold\n";
    say(on(March, 2), "Ana checks out M1", lib.check_out(ana, Barcode("M1"), on(March, 2)));
    say(on(March, 2), "Ana checks out S1", lib.check_out(ana, Barcode("S1"), on(March, 2)));
    // loans_of returns a vector of copies, kept alive for the whole loop.
    // Each is on loan, so std::get<OnLoan> (which throws if the variant
    // holds anything else) is safe, and .due reads the due date.
    for (const Copy& c : lib.loans_of(ana)) {
        std::cout << "            " << c.barcode().str() << " due "
                  << format_date(std::get<OnLoan>(c.status()).due) << '\n';
    }
    say(on(March, 3), "Ben checks out M1", lib.check_out(ben, Barcode("M1"), on(March, 3)));
    say(on(March, 3), "Ben holds Moss", lib.place_hold(ben, moss));
    say(on(March, 3), "Chloe holds Moss", lib.place_hold(chloe, moss));
    say(on(March, 3), "Ben holds Sail", lib.place_hold(ben, sail));
    say(on(March, 20), "Ana renews M1", lib.renew(ana, Barcode("M1"), on(March, 20)));

    std::cout << "-- a late return goes to the hold shelf\n";
    // Three days late (due 23 March), and Ben is waiting: the verification trace.
    const CheckIn back = lib.check_in(Barcode("M1"), on(March, 26));
    std::cout << format_date(on(March, 26)) << "  M1 returned -> " << describe(back.outcome)
              << ", fine " << format_cents(back.fine);
    // set_aside_for is an optional MemberId: true here if the copy went to
    // a waiting member. find returns an optional Copy, and -> reaches the
    // Copy inside (M1 exists, so it is not empty); `held` is a copy of its
    // OnHoldShelf, taken before that temporary optional goes away at the
    // end of the line. *back.set_aside_for reads the id out of the optional.
    if (back.set_aside_for) {
        const OnHoldShelf held = std::get<OnHoldShelf>(copies.find(Barcode("M1"))->status());
        std::cout << ", set aside for " << members.find(*back.set_aside_for)->name() << " until "
                  << format_date(held.until);
    }
    std::cout << '\n';
    say(on(March, 27), "Chloe checks out M1", lib.check_out(chloe, Barcode("M1"), on(March, 27)));

    // Ben had until 29 March. On the 30th the morning job puts M1 back;
    // nobody else is waiting, so it goes to the open shelf.
    std::cout << "-- not collected\n";
    for (const Barcode& b : lib.expire_holds(on(March, 30))) {
        std::cout << format_date(on(March, 30)) << "  morning job: " << b.str()
                  << " back on the shelf\n";
    }
    say(on(March, 30), "Chloe checks out M1", lib.check_out(chloe, Barcode("M1"), on(March, 30)));

    // Chloe's loan was due 20 April. Each renewal runs 21 days from the day
    // it is made (to 6 May, then 22 May); the third is over the limit of 2.
    std::cout << "-- the renewal limit\n";
    say(on(April, 15), "Chloe renews M1", lib.renew(chloe, Barcode("M1"), on(April, 15)));
    say(on(May, 1), "Chloe renews M1", lib.renew(chloe, Barcode("M1"), on(May, 1)));
    say(on(May, 20), "Chloe renews M1", lib.renew(chloe, Barcode("M1"), on(May, 20)));
    // S1 was due 23 March and comes back 63 days late: 63 times 25 = 1575
    // cents, capped at 1000. With the earlier 0.75, Ana owes 10.75, which
    // blocks borrowing; after paying 6.00 Ana owes 4.75 and may borrow.
    std::cout << "-- fines\n";
    const CheckIn late = lib.check_in(Barcode("S1"), on(May, 25));
    std::cout << format_date(on(May, 25)) << "  S1 returned -> " << describe(late.outcome)
              << ", fine " << format_cents(late.fine) << " (capped)\n";
    std::cout << "            Ana owes " << format_cents(members.find(ana)->fines()) << '\n';
    say(on(May, 25), "Ana checks out S2", lib.check_out(ana, Barcode("S2"), on(May, 25)));
    say(on(May, 25), "Ana pays 6.00", lib.pay(ana, 600));
    std::cout << "            Ana owes " << format_cents(members.find(ana)->fines()) << '\n';
    say(on(May, 25), "Ana checks out S2", lib.check_out(ana, Barcode("S2"), on(May, 25)));

}
// [/snippet:demo]
