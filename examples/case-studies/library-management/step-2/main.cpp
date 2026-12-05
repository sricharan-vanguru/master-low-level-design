// Step 2: three members wait for one copy. It goes to them in order; a
// copy not collected, or a hold cancelled, passes it to the next.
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
int main() {
    InMemoryTitles titles;
    InMemoryCopies copies;
    InMemoryMembers members;
    Library lib(titles, copies, members);

    const Isbn moss("9780000000002");
    const MemberId ana{1};
    const MemberId ben{2};
    const MemberId chloe{3};
    const MemberId dev{4};
    lib.add_title(moss, "A Field Guide to Moss", "T. Brandt");
    lib.add_copy(Barcode("M1"), moss, on(March, 1));
    lib.add_member(ana, "Ana");
    lib.add_member(ben, "Ben");
    lib.add_member(chloe, "Chloe");
    lib.add_member(dev, "Dev");

    const auto queue = [&] {
        std::cout << "            waiting:";
        for (const MemberId id : {ben, chloe, dev}) {
            if (const auto place = lib.hold_position(id, moss)) {
                std::cout << ' ' << members.find(id)->name() << " #" << *place;
            }
        }
        std::cout << '\n';
    };
    const auto shelf = [&](Date today) {
        const CopyStatus status = copies.find(Barcode("M1"))->status();
        if (const auto* held = std::get_if<OnHoldShelf>(&status)) {
            std::cout << format_date(today) << "  M1 set aside for "
                      << members.find(held->member)->name() << " until "
                      << format_date(held->until) << '\n';
        }
    };

    std::cout << "-- three members wait\n";
    say(on(March, 2), "Ana checks out M1", lib.check_out(ana, Barcode("M1"), on(March, 2)));
    say(on(March, 3), "Ben holds Moss", lib.place_hold(ben, moss));
    say(on(March, 3), "Chloe holds Moss", lib.place_hold(chloe, moss));
    say(on(March, 4), "Dev holds Moss", lib.place_hold(dev, moss));
    say(on(March, 4), "Ben holds Moss again", lib.place_hold(ben, moss));
    queue();
    say(on(March, 10), "Ana renews M1", lib.renew(ana, Barcode("M1"), on(March, 10)));

    std::cout << "-- served in order\n";
    say(on(March, 12), "M1 returned", lib.check_in(Barcode("M1"), on(March, 12)).outcome);
    shelf(on(March, 12));
    queue();
    for (const Barcode& b : lib.expire_holds(on(March, 16))) {
        std::cout << format_date(on(March, 16)) << "  morning job: " << b.str()
                  << " not collected\n";
    }
    shelf(on(March, 16));
    say(on(March, 17), "Chloe cancels the hold", lib.cancel_hold(chloe, moss, on(March, 17)));
    shelf(on(March, 17));
    say(on(March, 18), "Ben checks out M1", lib.check_out(ben, Barcode("M1"), on(March, 18)));
    say(on(March, 18), "Dev checks out M1", lib.check_out(dev, Barcode("M1"), on(March, 18)));
    say(on(March, 18), "Ben holds Moss again", lib.place_hold(ben, moss));
    queue();
}
// [/snippet:demo]
