// MOD-05 tests: multiplicities and lifecycle rules of an order.
#include "order.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <string>

using namespace lld::lifecycle;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false. LLD_CHECK_EQ(actual, expected) records a failure
// unless the two are equal, and prints both. LLD_CHECK_THROWS(expression,
// type) fails unless the expression throws that type of exception. They come
// from the site's small test header, lld_test.hpp.

// namespace { ... } with no name keeps the helper private to this file.
namespace {

// A draft order with one line: 1 of item "A" at 100 cents. Returned by
// value, so each test gets its own order.
Order draft_with_one_line() {
    Order order{CustomerId{1}};
    order.add_line("A", 1, 100);
    return order;
}

}  // namespace

// "A" added again (2 more) does not make a second line: one line, quantity 3.
LLD_TEST(adding_the_same_item_merges_lines) {
    Order order = draft_with_one_line();
    order.add_line("A", 2, 100);
    LLD_CHECK_EQ(order.lines().size(), std::size_t{1});
    LLD_CHECK_EQ(order.lines().front().quantity, 3);
}

// The lower bound of 1..* is enforced at place(): with no lines it throws,
// and the order is still a draft.
LLD_TEST(an_empty_order_cannot_be_placed) {
    Order order{CustomerId{1}};
    LLD_CHECK_THROWS(order.place(), std::logic_error);
    LLD_CHECK(order.state() == OrderState::draft);  // unchanged
}

// remove_line returns true when it removed something and false the second
// time. A draft may then be empty, but cannot be placed.
LLD_TEST(removing_the_last_line_is_allowed_while_draft) {
    Order order = draft_with_one_line();
    LLD_CHECK(order.remove_line("A"));
    LLD_CHECK(!order.remove_line("A"));
    LLD_CHECK(order.lines().empty());  // 0 lines is fine for a draft...
    LLD_CHECK_THROWS(order.place(), std::logic_error);  // ...but not for placing
}

// After place(), every change to lines or coupon throws std::logic_error,
// and the checks after them prove nothing changed: still one line, no
// coupon (`!order.coupon()` is true for an empty optional), still placed.
LLD_TEST(a_placed_order_cannot_change) {
    Order order = draft_with_one_line();
    order.place();
    LLD_CHECK_THROWS(order.add_line("B", 1, 100), std::logic_error);
    LLD_CHECK_THROWS(order.remove_line("A"), std::logic_error);
    LLD_CHECK_THROWS(order.apply_coupon({"X", 5}), std::logic_error);
    LLD_CHECK_EQ(order.lines().size(), std::size_t{1});
    LLD_CHECK(!order.coupon());
    LLD_CHECK(order.state() == OrderState::placed);
}

// No tracking number as a draft or when placed; "T-1" once shipped. A second
// ship() is refused and does not overwrite the tracking number.
LLD_TEST(tracking_exists_exactly_when_shipped) {
    Order order = draft_with_one_line();
    LLD_CHECK(!order.tracking());
    order.place();
    LLD_CHECK(!order.tracking());
    order.ship("T-1");
    LLD_CHECK_EQ(*order.tracking(), std::string{"T-1"});
    LLD_CHECK_THROWS(order.ship("T-2"), std::logic_error);
    LLD_CHECK_EQ(*order.tracking(), std::string{"T-1"});
}

// Three separate orders, one per starting state: a draft and a placed order
// can be cancelled (and cancelling again is refused); a shipped one cannot,
// and stays shipped.
LLD_TEST(cancel_is_allowed_only_before_shipping) {
    Order draft = draft_with_one_line();
    draft.cancel();
    LLD_CHECK(draft.state() == OrderState::cancelled);

    Order placed = draft_with_one_line();
    placed.place();
    placed.cancel();
    LLD_CHECK(placed.state() == OrderState::cancelled);
    LLD_CHECK_THROWS(placed.cancel(), std::logic_error);  // already cancelled

    Order shipped = draft_with_one_line();
    shipped.place();
    shipped.ship("T-1");
    LLD_CHECK_THROWS(shipped.cancel(), std::logic_error);
    LLD_CHECK(shipped.state() == OrderState::shipped);
}

// 0..1 coupons: the second replaces the first, so the total is 100 less 10%
// = 90 cents, not 50% off. A bad coupon (0%) throws and leaves "SECOND" in
// place.
LLD_TEST(a_second_coupon_replaces_the_first) {
    Order order = draft_with_one_line();
    order.apply_coupon({"FIRST", 50});
    order.apply_coupon({"SECOND", 10});
    LLD_CHECK_EQ(order.coupon()->code, std::string{"SECOND"});
    LLD_CHECK_EQ(order.total_cents(), std::int64_t{90});
    LLD_CHECK_THROWS(order.apply_coupon({"BAD", 0}), std::invalid_argument);
    LLD_CHECK_EQ(order.coupon()->code, std::string{"SECOND"});
}
// [/snippet:tests]
