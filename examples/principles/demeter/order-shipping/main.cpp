// The same two orders, dispatched by the reaching code and by the new one.
#include <iostream>

#include "before.hpp"
#include "order.hpp"

int main() {
    // [snippet:usage]
    // Ana is a premium member; Ben is not. Ben's order is a gift for Cy.
    const Address ana_home{"Ana Silva", "1 Rua Nova", "1100-001", "PT"};
    const Address ben_home{"Ben Okafor", "9 Mill Lane", "D02 X285", "IE"};
    const Address gift_for_cy{"Cy Rossi", "4 Via Roma", "00184", "IT"};

    std::cout << "-- before --\n";
    // Each design runs inside its own { } block, so its objects are
    // destroyed at the closing brace. The customers are declared before the
    // orders that refer to them, so they live at least as long.
    {
        before::Customer ana{ana_home, before::Membership{true}};
        before::Customer ben{ben_home, before::Membership{false}};
        before::Order first{1, ana};
        before::Order gift{2, ben};
        gift.ship_to(gift_for_cy);  // copies the address into the order
        // to_text turns a Label into one line, with "PRIORITY " in front for
        // a priority parcel.
        std::cout << "order 1: " << to_text(before::dispatch(first)) << '\n';
        std::cout << "order 2: " << to_text(before::dispatch(gift)) << '\n';
        std::cout << "points: Ana " << ana.membership().points() << ", Ben "
                  << ben.membership().points() << '\n';
    }

    std::cout << "-- after --\n";
    {
        Customer ana{ana_home, Membership{true}};
        Customer ben{ben_home, Membership{false}};
        Order first{1, ana};
        Order gift{2, ben};
        gift.ship_to(gift_for_cy);
        std::cout << "order 1: " << to_text(dispatch(first)) << '\n';
        std::cout << "order 2: " << to_text(dispatch(gift)) << '\n';
        std::cout << "points: Ana " << ana.points() << ", Ben " << ben.points() << '\n';
    }
    // [/snippet:usage]
}
