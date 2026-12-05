#include <stdexcept>

#include "before.hpp"
#include "lld_test.hpp"
#include "order.hpp"

namespace {
const Address home{"Ana Silva", "1 Rua Nova", "1100-001", "PT"};
const Address friend_address{"Cy Rossi", "4 Via Roma", "00184", "IT"};
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// The bug the reaching code had: it never asked the order where to go.
LLD_TEST(before_sends_gifts_to_the_buyer) {
    before::Customer ana{home, before::Membership{false}};
    before::Order gift{7, ana};
    gift.ship_to(friend_address);
    LLD_CHECK(before::dispatch(gift).to == "Ana Silva");
}

// The fix: the label uses the gift address, and the points still go to
// Ana, who placed the order (10, as she is not premium).
LLD_TEST(a_gift_goes_to_the_gift_address) {
    Customer ana{home, Membership{false}};
    Order gift{7, ana};
    gift.ship_to(friend_address);
    LLD_CHECK(dispatch(gift).to == "Cy Rossi");
    LLD_CHECK(ana.points() == 10);  // the buyer still earns the points
}

// A premium member's parcel is marked priority and earns 20 points.
LLD_TEST(premium_orders_are_priority) {
    Customer ana{home, Membership{true}};
    Order order{1, ana};
    const Label label = dispatch(order);
    LLD_CHECK(label.priority);
    LLD_CHECK(ana.points() == 20);
}

// The rule now lives in one place, so it can protect itself.
// The second dispatch (the jammed printer) throws, the points stay at 20,
// and a shipped order refuses a new gift address. dispatch is
// [[nodiscard]]; `(void)` throws its Label away on purpose without a warning.
LLD_TEST(points_are_awarded_once) {
    Customer ana{home, Membership{true}};
    Order order{1, ana};
    (void)dispatch(order);
    LLD_CHECK_THROWS((void)dispatch(order), std::logic_error);
    LLD_CHECK(ana.points() == 20);
    LLD_CHECK_THROWS(order.ship_to(friend_address), std::logic_error);
}

// The old bug, pinned: two dispatches of one premium order give 20 + 20.
LLD_TEST(before_awards_points_every_time) {
    before::Customer ana{home, before::Membership{true}};
    before::Order order{1, ana};
    (void)before::dispatch(order);
    (void)before::dispatch(order);
    LLD_CHECK(ana.membership().points() == 40);
}

// For ordinary orders, both designs print the same label and award the
// same points, for premium and ordinary members alike.
LLD_TEST(ordinary_orders_are_unchanged) {
    // The loop runs twice, with premium = true and then premium = false.
    for (const bool premium : {true, false}) {
        before::Customer old_ana{home, before::Membership{premium}};
        before::Order old_order{1, old_ana};
        Customer ana{home, Membership{premium}};
        Order order{1, ana};
        LLD_CHECK(to_text(before::dispatch(old_order)) == to_text(dispatch(order)));
        LLD_CHECK(old_ana.membership().points() == ana.points());
    }
}
// [/snippet:tests]
