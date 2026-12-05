// Step 2: the step 1 tests, and coupons (UC-6): normalised codes, the
// stacking rules, the order they apply in, rounding, the floor at zero,
// refusals with reasons, and one use per customer across a paid order, a
// declined one, and a lost answer with a repeat. Tests are named after the
// acceptance criteria on the CS-08 page.

#include <cstddef>
#include <map>
#include <memory>
#include <ostream>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cart.hpp"
#include "catalog.hpp"
#include "checkout.hpp"
#include "coupon.hpp"
#include "coupon_book.hpp"
#include "fake_gateway.hpp"
#include "inventory.hpp"
#include "lld_test.hpp"
#include "pricing.hpp"

using namespace shop;

// LLD_CHECK_EQ prints both sides when they differ, so each type it compares
// needs an operator<<. They go in namespace shop so that the macro finds
// them next to the types (argument-dependent lookup).
namespace shop {
std::ostream& operator<<(std::ostream& out, Money money) { return out << to_string(money); }
std::ostream& operator<<(std::ostream& out, CartChange change) { return out << static_cast<int>(change); }
std::ostream& operator<<(std::ostream& out, SubmitStatus status) { return out << static_cast<int>(status); }
std::ostream& operator<<(std::ostream& out, OrderStatus status) { return out << to_string(status); }
std::ostream& operator<<(std::ostream& out, const Sku& sku) { return out << sku.str(); }
std::ostream& operator<<(std::ostream& out, CouponRefusal refusal) { return out << to_string(refusal); }
std::ostream& operator<<(std::ostream& out, CouponUse use) { return out << static_cast<int>(use); }
}  // namespace shop

namespace {

const Sku tea("tea-500g");
const Sku mug("mug-blue");
const Sku kettle("kettle-1l");
const Sku spoon("spoon");
const CustomerId alice("alice");
const CustomerId bob("bob");

// The demo's two promotions, made fresh for each World, which owns them.
std::vector<std::unique_ptr<Promotion>> shop_promotions() {
    std::vector<std::unique_ptr<Promotion>> promotions;
    promotions.push_back(std::make_unique<MultiBuy>("3 for 2 on tea", tea, 3, 2));
    promotions.push_back(std::make_unique<SpendAndSave>("10% off 50.00", dollars(50), 10));
    return promotions;
}

// [snippet:world]
// A shop with four products, stock, the two promotions, the coupons
// below, and a fake payment provider. Members are declared in the order
// they are needed: the pricer reads the catalog and the coupon book, and
// the checkout uses all of them. Members are built in the order declared,
// so the book exists when stocked fills it, just before the pricer is built.
struct World {
    Catalog catalog;
    Inventory inventory;
    CouponBook coupons;
    FakeGateway gateway;
    Pricer pricer;
    Checkout checkout;

    explicit World(std::vector<std::unique_ptr<Promotion>> promotions = shop_promotions())
        : pricer(stocked(catalog, inventory, coupons), std::move(promotions), coupons),
          checkout(pricer, inventory, coupons, gateway) {}

    // Fills the catalog and the stock, then hands the catalog to the pricer.
    // Called in the initializer list, so the shop is stocked before the
    // pricer and the checkout are built.
    static const Catalog& stocked(Catalog& catalog, Inventory& inventory, CouponBook& coupons) {
        catalog.add({tea, "Tea", Money{450}});
        catalog.add({mug, "Mug", dollars(12)});
        catalog.add({kettle, "Kettle", dollars(35)});
        catalog.add({spoon, "Spoon", dollars(2)});
        inventory.receive(tea, 10);
        inventory.receive(mug, 5);
        inventory.receive(kettle, 2);
        inventory.receive(spoon, 20);
        // Code, value, minimum spend (after promotions), not with promotions.
        coupons.add({"SAVE10", PercentOff{10}, Money{}, false});
        coupons.add({"SAVE20", PercentOff{20}, Money{}, false});
        coupons.add({"WELCOME15", PercentOff{15}, Money{}, true});
        coupons.add({"ALL100", PercentOff{100}, Money{}, false});
        coupons.add({"TAKE5", AmountOff{dollars(5)}, dollars(30), false});
        coupons.add({"TAKE3", AmountOff{dollars(3)}, Money{}, false});
        coupons.add({"TAKE1", AmountOff{dollars(1)}, Money{}, false});
        coupons.add({"GIFT10", AmountOff{dollars(10)}, Money{}, false});
        coupons.add({"FIRST2", AmountOff{dollars(2)}, Money{}, true});
        return catalog;
    }

    // Prices the cart with the codes, and places it at the total a customer
    // would be shown.
    SubmitResult place(const std::string& key, const CustomerId& customer, Cart& cart,
                       const std::vector<std::string>& codes = {}) {
        return checkout.submit({RequestKey(key), customer, pricer.quote(cart, customer, codes).total, codes}, cart);
    }
    // The cart priced for alice with these codes.
    [[nodiscard]] Quote with(const Cart& cart, const std::vector<std::string>& codes) const {
        return pricer.quote(cart, alice, codes);
    }
};

// A cart with these lines. Throws if the cart refuses one, so that a test
// with a mistake in its setup fails loudly instead of testing the wrong cart.
Cart cart_of(std::vector<CartLine> lines) {
    Cart cart;
    for (const CartLine& line : lines) {
        if (cart.add(line.sku, line.quantity) != CartChange::ok) throw std::logic_error("bad test cart");
    }
    return cart;
}
// [/snippet:world]

// A promotion that takes a fixed amount, to test the Pricer's own rules.
class Fixed final : public Promotion {
public:
    explicit Fixed(Money amount) : amount_(amount) {}
    [[nodiscard]] std::string label() const override { return "fixed"; }
    [[nodiscard]] Money discount(const std::vector<PricedLine>&, Money) const override { return amount_; }

private:
    Money amount_;
};

// A promotion list with a single Fixed promotion in it.
std::vector<std::unique_ptr<Promotion>> just(Money amount) {
    std::vector<std::unique_ptr<Promotion>> promotions;
    promotions.push_back(std::make_unique<Fixed>(amount));
    return promotions;
}

}  // namespace

// ---- UC-1 Manage the cart ----

// [snippet:cart-tests]
// Adds tea, a mug, then tea again: the cart has one tea line of 5, still
// in the order the lines were first added.
LLD_TEST(ac_1_1_adding_a_sku_again_merges_into_its_line) {
    Cart cart;
    LLD_CHECK_EQ(cart.add(tea, 2), CartChange::ok);
    LLD_CHECK_EQ(cart.add(mug, 1), CartChange::ok);
    LLD_CHECK_EQ(cart.add(tea, 3), CartChange::ok);
    LLD_CHECK(cart.lines() == (std::vector<CartLine>{{tea, 5}, {mug, 1}}));
}

// Tries 0, -1, and an add that would make 21 in one line: each is
// refused, and the line ends at exactly the most allowed, 20.
LLD_TEST(ac_1_2_a_quantity_out_of_range_is_refused_and_changes_nothing) {
    Cart cart;
    LLD_CHECK_EQ(cart.add(tea, 0), CartChange::bad_quantity);
    LLD_CHECK_EQ(cart.add(tea, -1), CartChange::bad_quantity);
    LLD_CHECK_EQ(cart.add(tea, 15), CartChange::ok);
    LLD_CHECK_EQ(cart.add(tea, 6), CartChange::bad_quantity);  // 21 in one line
    LLD_CHECK_EQ(cart.add(tea, 5), CartChange::ok);            // 20 is the most
    LLD_CHECK(cart.lines() == (std::vector<CartLine>{{tea, 20}}));
}

// Fills the cart with max_lines different SKUs: a new SKU is refused,
// but more of a SKU already there is fine.
LLD_TEST(ac_1_3_a_full_cart_refuses_a_new_line_but_not_more_of_a_line) {
    Cart cart;
    for (std::size_t i = 0; i < Cart::max_lines; ++i) {
        LLD_CHECK_EQ(cart.add(Sku("sku-" + std::to_string(i)), 1), CartChange::ok);
    }
    LLD_CHECK_EQ(cart.add(tea, 1), CartChange::too_many_lines);
    LLD_CHECK_EQ(cart.add(Sku("sku-0"), 1), CartChange::ok);
    LLD_CHECK_EQ(cart.lines().size(), Cart::max_lines);
}

// Sets one line to 7 and another to 0 (removed); a SKU not in the cart
// and quantities out of range are refused and change nothing.
LLD_TEST(ac_1_4_set_quantity_changes_or_removes_a_line) {
    Cart cart = cart_of({{tea, 2}, {mug, 1}});
    LLD_CHECK_EQ(cart.set_quantity(tea, 7), CartChange::ok);
    LLD_CHECK_EQ(cart.set_quantity(mug, 0), CartChange::ok);
    LLD_CHECK_EQ(cart.set_quantity(kettle, 1), CartChange::not_in_cart);
    LLD_CHECK_EQ(cart.set_quantity(tea, -1), CartChange::bad_quantity);
    LLD_CHECK_EQ(cart.set_quantity(tea, 21), CartChange::bad_quantity);
    LLD_CHECK(cart.lines() == (std::vector<CartLine>{{tea, 7}}));
}

// A price change in the catalog shows in the next quote of the same cart:
// the cart never held a price.
LLD_TEST(ac_1_5_the_cart_keeps_no_prices) {
    World w;
    Cart cart = cart_of({{mug, 1}});
    LLD_CHECK_EQ(w.pricer.quote(cart).total, dollars(12));
    w.catalog.set_price(mug, dollars(14));
    LLD_CHECK_EQ(w.pricer.quote(cart).total, dollars(14));
}
// [/snippet:cart-tests]

// ---- UC-2 Price the cart ----

// [snippet:pricing-tests]
// The demo's cart: 60.50, less 4.50 for the tea, less 10% of what is
// left (56.00), is 50.40.
LLD_TEST(ac_2_1_the_demo_cart_prices_line_by_line_then_promotion_by_promotion) {
    World w;
    const Quote quote = w.pricer.quote(cart_of({{tea, 3}, {mug, 1}, {kettle, 1}}));
    LLD_CHECK_EQ(quote.subtotal, Money{6050});
    LLD_CHECK_EQ(quote.discounts.size(), std::size_t{2});
    LLD_CHECK_EQ(quote.discounts[0].amount, Money{450});
    LLD_CHECK_EQ(quote.discounts[1].amount, Money{560});  // 10% of 56.00, after the tea
    LLD_CHECK_EQ(quote.total, Money{5040});
}

// Two teas are not a group of three, so nothing is free; seven teas are
// two groups, so two are free.
LLD_TEST(ac_2_2_a_multi_buy_counts_only_full_groups) {
    World w;
    LLD_CHECK_EQ(w.pricer.quote(cart_of({{tea, 2}})).total, Money{900});
    LLD_CHECK_EQ(w.pricer.quote(cart_of({{tea, 7}})).total, Money{2250});  // two free of seven
}

LLD_TEST(ac_2_3_spend_and_save_measures_after_earlier_promotions) {
    World w;
    // 13.50 + 35.00 + 2.00 = 50.50, but 46.00 after the tea: no 10%.
    const Quote quote = w.pricer.quote(cart_of({{tea, 3}, {kettle, 1}, {spoon, 1}}));
    LLD_CHECK_EQ(quote.subtotal, Money{5050});
    LLD_CHECK_EQ(quote.discounts.size(), std::size_t{1});
    LLD_CHECK_EQ(quote.total, Money{4600});
}

// percent_of at the half-cent edges, and its refusals.
LLD_TEST(ac_2_4_a_percentage_rounds_to_the_nearest_cent_half_up) {
    LLD_CHECK_EQ(percent_of(Money{5045}, 10), Money{505});  // 5.045
    LLD_CHECK_EQ(percent_of(Money{5044}, 10), Money{504});
    LLD_CHECK_EQ(percent_of(Money{5}, 10), Money{1});  // half a cent
    LLD_CHECK_EQ(percent_of(Money{4}, 10), Money{0});
    LLD_CHECK_THROWS(static_cast<void>(percent_of(Money{-1}, 10)), std::invalid_argument);
    LLD_CHECK_THROWS(static_cast<void>(percent_of(Money{1}, 101)), std::invalid_argument);
}

// A promotion worth more than the cart is cut to the cart's value, and a
// promotion that returns a negative amount is caught as a bug.
LLD_TEST(ac_2_5_a_discount_never_takes_the_total_below_zero) {
    World w(just(dollars(100)));
    const Quote quote = w.pricer.quote(cart_of({{mug, 1}}));
    LLD_CHECK_EQ(quote.discounts[0].amount, dollars(12));
    LLD_CHECK_EQ(quote.total, Money{});
    World broken(just(Money{-1}));
    LLD_CHECK_THROWS(static_cast<void>(broken.pricer.quote(cart_of({{mug, 1}}))), std::logic_error);
}

// A removed product is listed as unavailable, and the rest is priced.
LLD_TEST(ac_2_6_a_product_no_longer_sold_is_listed_not_priced) {
    World w;
    w.catalog.remove(kettle);
    const Quote quote = w.pricer.quote(cart_of({{mug, 1}, {kettle, 1}}));
    LLD_CHECK(quote.unavailable == std::vector<Sku>{kettle});
    LLD_CHECK_EQ(quote.lines.size(), std::size_t{1});
    LLD_CHECK_EQ(quote.total, dollars(12));
}

// Promotions with impossible settings, and a null promotion, throw when
// they are made, not later when a cart is priced.
LLD_TEST(ac_2_7_a_promotion_that_makes_no_sense_is_refused_when_built) {
    LLD_CHECK_THROWS(MultiBuy("x", tea, 3, 3), std::invalid_argument);
    LLD_CHECK_THROWS(MultiBuy("x", tea, 3, 0), std::invalid_argument);
    LLD_CHECK_THROWS(SpendAndSave("x", dollars(50), 0), std::invalid_argument);
    LLD_CHECK_THROWS(SpendAndSave("x", Money{-1}, 10), std::invalid_argument);
    Catalog catalog;
    const CouponBook book;
    std::vector<std::unique_ptr<Promotion>> with_null;
    with_null.push_back(nullptr);
    LLD_CHECK_THROWS(Pricer(catalog, std::move(with_null), book), std::invalid_argument);
}
// [/snippet:pricing-tests]

// ---- UC-3 Place an order ----

// [snippet:place-tests]
// The happy path: one charge for the quoted total, the stock sold, and the
// cart emptied.
LLD_TEST(ac_3_1_a_placed_order_is_charged_once_and_its_stock_sold) {
    World w;
    Cart cart = cart_of({{tea, 3}, {mug, 1}, {kettle, 1}});
    const SubmitResult result = w.place("k-1", alice, cart);
    LLD_CHECK_EQ(result.status, SubmitStatus::placed);
    LLD_CHECK_EQ(result.order->status(), OrderStatus::paid);
    LLD_CHECK_EQ(result.order->total(), Money{5040});
    LLD_CHECK_EQ(w.gateway.charged(alice), Money{5040});
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{1});
    LLD_CHECK_EQ(w.inventory.sold(tea), 3);
    LLD_CHECK_EQ(w.inventory.available(kettle), 1);
    LLD_CHECK(cart.empty());
}

// The price rises after the customer saw it: the order is refused with
// the new total, nothing is reserved or charged, and the same key then
// works with the new total.
LLD_TEST(ac_3_2_a_changed_total_is_refused_and_does_not_use_up_the_key) {
    World w;
    Cart cart = cart_of({{kettle, 1}});
    w.catalog.set_price(kettle, dollars(38));
    const SubmitResult refused = w.checkout.submit({RequestKey("k-1"), alice, dollars(35)}, cart);
    LLD_CHECK_EQ(refused.status, SubmitStatus::price_changed);
    LLD_CHECK_EQ(refused.quote.total, dollars(38));
    LLD_CHECK_EQ(w.inventory.reserved(kettle), 0);
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{0});
    LLD_CHECK_EQ(cart.lines().size(), std::size_t{1});
    const SubmitResult placed = w.checkout.submit({RequestKey("k-1"), alice, dollars(38)}, cart);
    LLD_CHECK_EQ(placed.status, SubmitStatus::placed);
}

// Two of three lines are short: every short SKU is named, the one with
// enough stock is not reserved either, and no order exists.
LLD_TEST(ac_3_3_short_stock_reserves_nothing_and_names_every_short_sku) {
    World w;
    Cart cart = cart_of({{tea, 2}, {mug, 6}, {kettle, 3}});
    const SubmitResult result = w.place("k-1", alice, cart);
    LLD_CHECK_EQ(result.status, SubmitStatus::out_of_stock);
    LLD_CHECK(result.short_skus == (std::vector<Sku>{kettle, mug}));  // in SKU order
    LLD_CHECK_EQ(w.inventory.available(tea), 10);
    LLD_CHECK_EQ(w.inventory.reserved(tea), 0);
    LLD_CHECK(w.checkout.find(OrderId("order-1001")) == nullptr);
}

// An empty cart, then a cart whose product was removed after the customer
// saw the total: both are refused before any charge.
LLD_TEST(ac_3_4_an_empty_cart_or_a_product_no_longer_sold_is_refused) {
    World w;
    Cart empty;
    LLD_CHECK_EQ(w.checkout.submit({RequestKey("k-1"), alice, Money{}}, empty).status, SubmitStatus::empty_cart);
    Cart cart = cart_of({{mug, 1}, {kettle, 1}});
    const Money shown = w.pricer.quote(cart).total;
    w.catalog.remove(kettle);
    const SubmitResult result = w.checkout.submit({RequestKey("k-1"), alice, shown}, cart);
    LLD_CHECK_EQ(result.status, SubmitStatus::unavailable_product);
    LLD_CHECK(result.quote.unavailable == std::vector<Sku>{kettle});
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{0});
}

// A declined card: the order exists but failed, with the reason, and its
// stock is available again.
LLD_TEST(ac_3_5_a_declined_card_fails_the_order_and_frees_its_stock) {
    World w;
    w.gateway.decline(alice);
    Cart cart = cart_of({{mug, 2}});
    const SubmitResult result = w.place("k-1", alice, cart);
    LLD_CHECK_EQ(result.status, SubmitStatus::placed);
    LLD_CHECK_EQ(result.order->status(), OrderStatus::payment_failed);
    LLD_CHECK_EQ(result.order->failure(), std::string("Your card was declined."));
    LLD_CHECK_EQ(w.inventory.available(mug), 5);
    LLD_CHECK_EQ(w.inventory.reserved(mug), 0);
    LLD_CHECK_EQ(w.gateway.charged(alice), Money{});
}

// A promotion takes the whole total: the order is paid and its stock sold
// without calling the gateway, which refuses a charge of zero.
LLD_TEST(ac_3_6_an_order_with_nothing_to_pay_is_paid_without_a_charge) {
    World w(just(dollars(1000)));
    Cart cart = cart_of({{mug, 1}});
    const SubmitResult result = w.place("k-1", alice, cart);
    LLD_CHECK_EQ(result.order->status(), OrderStatus::paid);
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{0});
    LLD_CHECK_EQ(w.inventory.sold(mug), 1);
}

// A price change after the order is placed does not change the order.
LLD_TEST(ac_3_7_an_order_keeps_the_price_it_was_placed_at) {
    World w;
    Cart cart = cart_of({{kettle, 1}});
    static_cast<void>(w.place("k-1", alice, cart));
    w.catalog.set_price(kettle, dollars(99));
    const Order* order = w.checkout.find(OrderId("order-1001"));
    LLD_CHECK_EQ(order->total(), dollars(35));
    LLD_CHECK_EQ(order->quote().lines[0].unit, dollars(35));
}
// [/snippet:place-tests]

// ---- UC-4 Repeat and recover ----

// [snippet:repeat-tests]
// The same request twice (a double click): the second returns the first
// order, and the card is charged once.
LLD_TEST(ac_4_1_the_same_key_twice_is_one_order_and_one_charge) {
    World w;
    Cart cart = cart_of({{mug, 1}});
    const SubmitRequest request{RequestKey("k-1"), alice, dollars(12)};
    LLD_CHECK_EQ(w.checkout.submit(request, cart).status, SubmitStatus::placed);
    const SubmitResult again = w.checkout.submit(request, cart);  // the cart is empty now
    LLD_CHECK_EQ(again.status, SubmitStatus::duplicate);
    LLD_CHECK_EQ(again.order->id().str(), std::string("order-1001"));
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{1});
    LLD_CHECK_EQ(w.inventory.sold(mug), 1);
}

// The same key with another total or another customer is refused, and
// does nothing to the other cart.
LLD_TEST(ac_4_2_the_same_key_for_another_request_is_refused) {
    World w;
    Cart cart = cart_of({{mug, 1}});
    static_cast<void>(w.checkout.submit({RequestKey("k-1"), alice, dollars(12)}, cart));
    Cart other = cart_of({{kettle, 1}});
    LLD_CHECK_EQ(w.checkout.submit({RequestKey("k-1"), alice, dollars(35)}, other).status, SubmitStatus::key_reused);
    LLD_CHECK_EQ(w.checkout.submit({RequestKey("k-1"), bob, dollars(12)}, other).status, SubmitStatus::key_reused);
    LLD_CHECK_EQ(w.inventory.reserved(kettle), 0);
    LLD_CHECK_EQ(other.lines().size(), std::size_t{1});
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{1});
}

LLD_TEST(ac_4_3_a_lost_answer_leaves_the_order_waiting_and_a_retry_charges_once) {
    // applied: the card was charged and the answer lost. Not applied: the
    // request never arrived. The shop cannot tell the two apart.
    for (const bool applied : {false, true}) {
        World w;
        Cart cart = cart_of({{kettle, 1}});
        w.gateway.fail_next(applied);
        const SubmitResult result = w.place("k-1", alice, cart);
        LLD_CHECK_EQ(result.order->status(), OrderStatus::awaiting_payment);
        LLD_CHECK_EQ(w.inventory.reserved(kettle), 1);
        LLD_CHECK_EQ(w.gateway.charged(alice), applied ? dollars(35) : Money{});
        LLD_CHECK(w.checkout.awaiting_payment() == std::vector<OrderId>{OrderId("order-1001")});
        LLD_CHECK_EQ(w.checkout.retry_payments(), std::size_t{0});
        LLD_CHECK_EQ(w.checkout.find(OrderId("order-1001"))->status(), OrderStatus::paid);
        LLD_CHECK_EQ(w.gateway.charged(alice), dollars(35));
        LLD_CHECK_EQ(w.gateway.approved(), std::size_t{1});
        LLD_CHECK_EQ(w.inventory.sold(kettle), 1);
    }
}

// A retry that also gets no answer leaves the order waiting; the next one
// pays it; after that, a retry has nothing to do and calls no one.
LLD_TEST(ac_4_4_a_retry_with_no_answer_again_keeps_waiting) {
    World w;
    Cart cart = cart_of({{kettle, 1}});
    w.gateway.fail_next();
    static_cast<void>(w.place("k-1", alice, cart));
    w.gateway.fail_next();
    LLD_CHECK_EQ(w.checkout.retry_payments(), std::size_t{1});
    LLD_CHECK_EQ(w.checkout.retry_payments(), std::size_t{0});
    const std::size_t calls = w.gateway.calls();
    LLD_CHECK_EQ(w.checkout.retry_payments(), std::size_t{0});  // nothing waits: no call
    LLD_CHECK_EQ(w.gateway.calls(), calls);
}

// The fake itself: a repeat gets the first answer, a different customer
// or amount under a key is a conflict, and a decline is repeated too.
LLD_TEST(ac_4_5_the_fake_gateway_keeps_the_contract) {
    FakeGateway gateway;
    LLD_CHECK(gateway.charge("order-1", alice, dollars(5)).status == ChargeStatus::approved);
    LLD_CHECK(gateway.charge("order-1", alice, dollars(5)).status == ChargeStatus::approved);
    LLD_CHECK(gateway.charge("order-1", alice, dollars(6)).status == ChargeStatus::conflict);
    LLD_CHECK(gateway.charge("order-1", bob, dollars(5)).status == ChargeStatus::conflict);
    LLD_CHECK_EQ(gateway.charged(alice), dollars(5));
    gateway.decline(bob);
    LLD_CHECK(gateway.charge("order-2", bob, dollars(5)).status == ChargeStatus::declined);
    LLD_CHECK(gateway.charge("order-2", bob, dollars(5)).status == ChargeStatus::declined);
    LLD_CHECK_EQ(gateway.approved(), std::size_t{1});
}

LLD_TEST(ac_4_6_a_conflict_from_the_gateway_is_a_bug_and_throws) {
    // The order id is the payment key. If something else charged under it,
    // the shop has a bug: a conflict is not an answer to show a customer.
    World w;
    static_cast<void>(w.gateway.charge("order-1001", bob, dollars(1)));
    Cart cart = cart_of({{mug, 1}});
    LLD_CHECK_THROWS(static_cast<void>(w.place("k-1", alice, cart)), std::logic_error);
    LLD_CHECK_EQ(w.checkout.find(OrderId("order-1001"))->status(), OrderStatus::awaiting_payment);
}
// [/snippet:repeat-tests]

// ---- UC-5 Order and stock transitions ----

// An order that is paid or failed refuses every further move.
LLD_TEST(ac_5_1_an_order_moves_once) {
    Order order(OrderId("order-1"), alice, Quote{});
    order.mark_paid();
    LLD_CHECK_THROWS(order.mark_paid(), std::logic_error);
    LLD_CHECK_THROWS(order.mark_failed("late"), std::logic_error);
    Order failed(OrderId("order-2"), alice, Quote{});
    failed.mark_failed("declined");
    LLD_CHECK_THROWS(failed.mark_paid(), std::logic_error);
}

// One reservation per order, settled once; the three piles still add up to
// what was received; bad quantities throw.
LLD_TEST(ac_5_2_stock_is_reserved_once_and_settled_once) {
    Inventory inventory;
    inventory.receive(tea, 5);
    const OrderId order("order-1");
    LLD_CHECK(inventory.reserve(order, {{tea, 2}}).ok);
    LLD_CHECK_THROWS(static_cast<void>(inventory.reserve(order, {{tea, 1}})), std::logic_error);
    inventory.commit(order);
    LLD_CHECK_THROWS(inventory.commit(order), std::logic_error);
    LLD_CHECK_THROWS(inventory.release(order), std::logic_error);
    LLD_CHECK_EQ(inventory.available(tea) + inventory.reserved(tea) + inventory.sold(tea), 5);
    LLD_CHECK_THROWS(static_cast<void>(inventory.reserve(OrderId("order-2"), {{tea, 0}})), std::invalid_argument);
    LLD_CHECK_THROWS(inventory.receive(tea, 0), std::invalid_argument);
}

// Two lines of 2 teas need 4, and only 3 are in stock: reserve adds them
// up before it checks, so it refuses and moves nothing.
LLD_TEST(ac_5_3_reserve_counts_a_sku_named_twice_once) {
    Inventory inventory;
    inventory.receive(tea, 3);
    const ReserveResult result = inventory.reserve(OrderId("order-1"), {{tea, 2}, {tea, 2}});
    LLD_CHECK(!result.ok);
    LLD_CHECK(result.short_skus == std::vector<Sku>{tea});
    LLD_CHECK_EQ(inventory.available(tea), 3);
}

// ---- UC-6 Coupons (new in step 2) ----

// [snippet:coupon-tests]
// These tests read coupons and rejected with .at(i), not [i]: if a bug
// leaves the list shorter, .at throws, which the test runner reports as a
// failure, where [i] would read past the end.

// Codes are trimmed and upper-cased before every lookup, so " save10\t"
// and "Save10" find SAVE10; a space inside a code is kept, and a code that
// is the same as another once normalised cannot be added.
LLD_TEST(ac_6_1_codes_are_normalised_before_lookup) {
    LLD_CHECK_EQ(normalise_code(" save10\t"), std::string("SAVE10"));
    LLD_CHECK_EQ(normalise_code("\n Take 3 \r"), std::string("TAKE 3"));
    LLD_CHECK_EQ(normalise_code("   "), std::string());
    World w;
    LLD_CHECK(w.coupons.find(" Save10 ") != nullptr);
    LLD_CHECK(w.coupons.find("SAVE 10") == nullptr);
    LLD_CHECK_THROWS(w.coupons.add({" save10", PercentOff{5}, Money{}, false}), std::invalid_argument);
    const Quote quote = w.with(cart_of({{mug, 1}}), {"  save10 "});
    LLD_CHECK_EQ(quote.coupons.size(), std::size_t{1});
    LLD_CHECK_EQ(quote.coupons.at(0).code, std::string("SAVE10"));
    LLD_CHECK_EQ(quote.total, Money{1080});
}

// Two amount coupons both apply; a second percentage coupon is refused,
// whichever of the two is entered first.
LLD_TEST(ac_6_2_amount_coupons_stack_but_only_one_percentage_coupon_applies) {
    World w;
    const Cart cart = cart_of({{kettle, 1}});  // 35.00, no promotion applies
    const Quote amounts = w.with(cart, {"TAKE3", "TAKE1"});
    LLD_CHECK_EQ(amounts.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(amounts.total, Money{3100});
    LLD_CHECK(amounts.rejected.empty());
    const Quote percentages = w.with(cart, {"SAVE20", "SAVE10"});
    LLD_CHECK_EQ(percentages.coupons.size(), std::size_t{1});
    LLD_CHECK_EQ(percentages.coupons.at(0).code, std::string("SAVE20"));
    LLD_CHECK_EQ(percentages.total, Money{2800});
    LLD_CHECK_EQ(percentages.rejected.size(), std::size_t{1});
    LLD_CHECK_EQ(percentages.rejected.at(0).entered, std::string("SAVE10"));
    LLD_CHECK_EQ(percentages.rejected.at(0).reason, CouponRefusal::one_percentage_only);
}

// A third coupon is refused, of either kind; a refused coupon does not
// take one of the two places.
LLD_TEST(ac_6_3_at_most_two_coupons_apply) {
    World w;
    const Cart cart = cart_of({{kettle, 1}});
    const Quote three = w.with(cart, {"SAVE10", "TAKE3", "TAKE1"});
    LLD_CHECK_EQ(three.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(three.rejected.size(), std::size_t{1});
    LLD_CHECK_EQ(three.rejected.at(0).entered, std::string("TAKE1"));
    LLD_CHECK_EQ(three.rejected.at(0).reason, CouponRefusal::too_many_coupons);
    const Quote amounts = w.with(cart, {"TAKE3", "TAKE1", "GIFT10"});
    LLD_CHECK_EQ(amounts.rejected.size(), std::size_t{1});
    LLD_CHECK_EQ(amounts.rejected.at(0).reason, CouponRefusal::too_many_coupons);
    const Quote after_refusal = w.with(cart, {"NOPE", "TAKE3", "TAKE1"});
    LLD_CHECK_EQ(after_refusal.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(after_refusal.rejected.at(0).reason, CouponRefusal::unknown_code);
}

// The demo cart is 50.40 after its two promotions. Entered as TAKE3 then
// SAVE10, the percentage still goes first: 10% of 50.40 is 5.04, then 3.00,
// so 42.36. Amounts first would give 10% of 47.40 = 4.74, so 42.66.
LLD_TEST(ac_6_4_promotions_then_the_percentage_coupon_then_amount_coupons) {
    World w;
    const Quote quote = w.with(cart_of({{tea, 3}, {mug, 1}, {kettle, 1}}), {"TAKE3", "SAVE10"});
    LLD_CHECK_EQ(quote.discounts.size(), std::size_t{2});
    LLD_CHECK_EQ(quote.after_promotions, Money{5040});
    LLD_CHECK_EQ(quote.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(quote.coupons.at(0).code, std::string("SAVE10"));
    LLD_CHECK_EQ(quote.coupons.at(0).amount, Money{504});
    LLD_CHECK_EQ(quote.coupons.at(1).code, std::string("TAKE3"));
    LLD_CHECK_EQ(quote.coupons.at(1).amount, dollars(3));
    LLD_CHECK_EQ(quote.total, Money{4236});
    // Two amount coupons go in the order entered: the second takes what is
    // left, so the order shows in the amounts.
    const Quote amounts = w.with(cart_of({{mug, 1}}), {"GIFT10", "TAKE3"});
    LLD_CHECK_EQ(amounts.coupons.at(0).amount, dollars(10));
    LLD_CHECK_EQ(amounts.coupons.at(1).amount, dollars(2));
}

// WELCOME15 and FIRST2 are marked "not with promotions": refused on the
// demo cart, where two promotions applied, but fine on a cart where the
// promotions exist and take nothing.
LLD_TEST(ac_6_5_a_not_with_promotions_coupon_is_refused_if_any_promotion_applied) {
    World w;
    // 3 for 2 applies to three teas.
    const Quote with_promotion = w.with(cart_of({{tea, 3}}), {"WELCOME15", "FIRST2"});
    LLD_CHECK_EQ(with_promotion.discounts.size(), std::size_t{1});
    LLD_CHECK(with_promotion.coupons.empty());
    LLD_CHECK_EQ(with_promotion.rejected.size(), std::size_t{2});
    LLD_CHECK_EQ(with_promotion.rejected.at(0).reason, CouponRefusal::not_with_promotions);
    LLD_CHECK_EQ(with_promotion.rejected.at(1).reason, CouponRefusal::not_with_promotions);
    LLD_CHECK_EQ(with_promotion.total, Money{900});
    const Quote without = w.with(cart_of({{mug, 1}}), {"WELCOME15", "FIRST2"});
    LLD_CHECK(without.discounts.empty());
    LLD_CHECK_EQ(without.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(without.total, Money{820});  // 12.00 - 1.80 - 2.00
}

// TAKE5 needs 30.00 after promotions. Six teas and two spoons are 31.00,
// but 22.00 once two teas are free: refused. Exactly 30.00 is enough, and
// a percentage coupon applied first does not count against the minimum.
LLD_TEST(ac_6_6_a_minimum_spend_is_checked_against_the_total_after_promotions) {
    World w;
    const Quote below = w.with(cart_of({{tea, 6}, {spoon, 2}}), {"TAKE5"});
    LLD_CHECK_EQ(below.subtotal, Money{3100});
    LLD_CHECK_EQ(below.after_promotions, Money{2200});
    LLD_CHECK(below.coupons.empty());
    LLD_CHECK_EQ(below.rejected.at(0).reason, CouponRefusal::minimum_spend_not_met);
    LLD_CHECK_EQ(below.rejected.at(0).text,
                 std::string("TAKE5 needs a spend of 30.00 after promotions; this order is 22.00."));
    const Quote exactly = w.with(cart_of({{mug, 1}, {spoon, 9}}), {"SAVE10", "TAKE5"});
    LLD_CHECK_EQ(exactly.after_promotions, dollars(30));
    LLD_CHECK_EQ(exactly.coupons.size(), std::size_t{2});
    LLD_CHECK_EQ(exactly.total, Money{2200});  // 30.00 - 3.00 - 5.00; 27.00 after SAVE10 is fine
    w.catalog.set_price(spoon, Money{199});  // now 29.91: short by 9 cents
    // A named Quote, not a temporary: LLD_CHECK_EQ binds a reference to
    // what .at(0) returns, which would dangle once a temporary Quote died.
    const Quote short_by_9 = w.with(cart_of({{mug, 1}, {spoon, 9}}), {"TAKE5"});
    LLD_CHECK_EQ(short_by_9.rejected.at(0).reason, CouponRefusal::minimum_spend_not_met);
}

// A percentage coupon rounds to the nearest cent, a half cent up: 15% of
// 16.50 is 2.475, so 2.48; 15% of 16.49 is 2.4735, so 2.47. 10% of 0.05 is
// half a cent, so 0.01; 10% of 0.04 rounds to 0.00, so that coupon is
// refused as taking nothing off, and not used up.
LLD_TEST(ac_6_7_a_percentage_coupon_rounds_to_the_nearest_cent_half_up) {
    World w;
    const Quote up = w.with(cart_of({{tea, 1}, {mug, 1}}), {"WELCOME15"});
    LLD_CHECK_EQ(up.coupons.at(0).amount, Money{248});
    LLD_CHECK_EQ(up.total, Money{1402});
    w.catalog.set_price(mug, Money{1199});
    const Quote down = w.with(cart_of({{tea, 1}, {mug, 1}}), {"WELCOME15"});  // named: see ac_6_6_a
    LLD_CHECK_EQ(down.coupons.at(0).amount, Money{247});
    const Sku sticker("sticker");
    w.catalog.add({sticker, "Sticker", Money{5}});
    const Quote half_cent = w.with(cart_of({{sticker, 1}}), {"SAVE10"});
    LLD_CHECK_EQ(half_cent.coupons.at(0).amount, Money{1});
    w.catalog.set_price(sticker, Money{4});
    const Quote nothing = w.with(cart_of({{sticker, 1}}), {"SAVE10"});
    LLD_CHECK(nothing.coupons.empty());
    LLD_CHECK_EQ(nothing.rejected.at(0).reason, CouponRefusal::nothing_to_take_off);
    LLD_CHECK_EQ(nothing.total, Money{4});
}

// GIFT10 on a 4.50 tea takes 4.50, not 10.00, and leaves nothing for
// TAKE3, which is refused rather than used up. ALL100 takes everything,
// and a coupon it leaves nothing for keeps its place from a third one.
// Such an order is paid without a charge, and its coupon is used.
LLD_TEST(ac_6_8_coupons_never_take_the_total_below_zero) {
    World w;
    const Quote quote = w.with(cart_of({{tea, 1}}), {"GIFT10", "TAKE3"});
    LLD_CHECK_EQ(quote.coupons.size(), std::size_t{1});
    LLD_CHECK_EQ(quote.coupons.at(0).amount, Money{450});
    LLD_CHECK_EQ(quote.total, Money{});
    LLD_CHECK_EQ(quote.rejected.at(0).entered, std::string("TAKE3"));
    LLD_CHECK_EQ(quote.rejected.at(0).reason, CouponRefusal::nothing_to_take_off);
    const Quote all = w.with(cart_of({{kettle, 1}}), {"ALL100", "TAKE1"});
    LLD_CHECK_EQ(all.coupons.at(0).amount, dollars(35));
    LLD_CHECK_EQ(all.total, Money{});
    LLD_CHECK_EQ(all.rejected.at(0).reason, CouponRefusal::nothing_to_take_off);
    // A coupon refused in pass 2 keeps its place: TAKE1, refused in pass 1
    // as the third, stays refused. Pass 1 refusals are listed first.
    const Quote kept = w.with(cart_of({{kettle, 1}}), {"ALL100", "TAKE3", "TAKE1"});
    LLD_CHECK_EQ(kept.coupons.size(), std::size_t{1});
    LLD_CHECK_EQ(kept.rejected.size(), std::size_t{2});
    LLD_CHECK_EQ(kept.rejected.at(0).entered, std::string("TAKE1"));
    LLD_CHECK_EQ(kept.rejected.at(0).reason, CouponRefusal::too_many_coupons);
    LLD_CHECK_EQ(kept.rejected.at(1).entered, std::string("TAKE3"));
    LLD_CHECK_EQ(kept.rejected.at(1).reason, CouponRefusal::nothing_to_take_off);
    Cart cart = cart_of({{tea, 1}});
    const SubmitResult result = w.place("k-1", alice, cart, {"GIFT10", "TAKE3"});
    LLD_CHECK_EQ(result.order->status(), OrderStatus::paid);
    LLD_CHECK_EQ(w.gateway.calls(), std::size_t{0});
    LLD_CHECK_EQ(w.coupons.use("GIFT10", alice), CouponUse::used);
    LLD_CHECK_EQ(w.coupons.use("TAKE3", alice), CouponUse::unused);
}

// Each refusal keeps the code as typed, a reason, and a sentence, in the
// order the codes were entered. An unknown code and a code entered twice
// (in another case) are refused; nothing is dropped in silence.
LLD_TEST(ac_6_9_every_refused_coupon_is_reported_with_a_reason) {
    World w;
    const Quote quote = w.with(cart_of({{kettle, 1}}), {"nope", "take3", " TAKE3 ", ""});
    LLD_CHECK_EQ(quote.coupons.size(), std::size_t{1});
    LLD_CHECK_EQ(quote.rejected.size(), std::size_t{3});
    LLD_CHECK_EQ(quote.rejected.at(0).entered, std::string("nope"));
    LLD_CHECK_EQ(quote.rejected.at(0).reason, CouponRefusal::unknown_code);
    LLD_CHECK_EQ(quote.rejected.at(0).text, std::string("There is no coupon NOPE."));
    LLD_CHECK_EQ(quote.rejected.at(1).entered, std::string(" TAKE3 "));
    LLD_CHECK_EQ(quote.rejected.at(1).reason, CouponRefusal::entered_twice);
    LLD_CHECK_EQ(quote.rejected.at(2).reason, CouponRefusal::unknown_code);
    for (const RejectedCoupon& rejected : quote.rejected) LLD_CHECK(!rejected.text.empty());
    LLD_CHECK_EQ(to_string(CouponRefusal::held_by_another_order), std::string_view("held by another order"));
}

// A paid order marks its coupon used for that customer: the next quote
// refuses it as already used. Another customer can still use it.
LLD_TEST(ac_6_10_a_coupon_is_used_once_per_customer_when_the_order_is_paid) {
    World w;
    Cart cart = cart_of({{kettle, 1}});
    const SubmitResult result = w.place("k-1", alice, cart, {"save10"});
    LLD_CHECK_EQ(result.order->status(), OrderStatus::paid);
    LLD_CHECK_EQ(result.order->total(), Money{3150});
    LLD_CHECK_EQ(w.gateway.charged(alice), Money{3150});
    LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::used);
    const Quote again = w.with(cart_of({{mug, 1}}), {"SAVE10"});
    LLD_CHECK_EQ(again.rejected.at(0).reason, CouponRefusal::already_used);
    LLD_CHECK_EQ(again.total, dollars(12));
    LLD_CHECK_EQ(w.pricer.quote(cart_of({{mug, 1}}), bob, {"SAVE10"}).total, Money{1080});
    LLD_CHECK_EQ(w.coupons.use("SAVE10", bob), CouponUse::unused);
}

// A declined card fails the order, and its coupons are free again: the
// same customer can use them on the next order.
LLD_TEST(ac_6_11_a_declined_payment_releases_the_coupon) {
    World w;
    w.gateway.decline(alice);
    Cart cart = cart_of({{kettle, 1}});
    const SubmitResult failed = w.place("k-1", alice, cart, {"SAVE10", "TAKE3"});
    LLD_CHECK_EQ(failed.order->status(), OrderStatus::payment_failed);
    LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::unused);
    LLD_CHECK_EQ(w.coupons.use("TAKE3", alice), CouponUse::unused);
    LLD_CHECK_EQ(w.with(cart_of({{kettle, 1}}), {"SAVE10", "TAKE3"}).coupons.size(), std::size_t{2});
}

// A lost answer leaves the order waiting and its coupon held: a repeat of
// the request (same key) returns the same order and holds nothing more;
// a new order meanwhile is refused the coupon and placed without it. The
// retry pays the first order once, and then the coupon is used.
LLD_TEST(ac_6_12_a_lost_answer_holds_the_coupon_and_a_retry_uses_it_once) {
    for (const bool applied : {false, true}) {
        World w;
        Cart cart = cart_of({{kettle, 1}});
        w.gateway.fail_next(applied);
        const SubmitRequest request{RequestKey("k-1"), alice, Money{3150}, {"SAVE10"}};
        LLD_CHECK_EQ(w.checkout.submit(request, cart).order->status(), OrderStatus::awaiting_payment);
        LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::held);

        Cart empty;
        const SubmitResult again = w.checkout.submit(request, empty);
        LLD_CHECK_EQ(again.status, SubmitStatus::duplicate);
        LLD_CHECK_EQ(again.order->id().str(), std::string("order-1001"));
        LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::held);

        Cart other = cart_of({{mug, 1}});
        const Quote other_quote = w.with(other, {"SAVE10"});
        LLD_CHECK_EQ(other_quote.rejected.at(0).reason, CouponRefusal::held_by_another_order);
        const SubmitResult second = w.place("k-2", alice, other, {"SAVE10"});
        LLD_CHECK_EQ(second.order->total(), dollars(12));  // placed without the coupon
        LLD_CHECK(second.order->quote().coupons.empty());

        LLD_CHECK_EQ(w.checkout.retry_payments(), std::size_t{0});
        LLD_CHECK_EQ(w.checkout.find(OrderId("order-1001"))->status(), OrderStatus::paid);
        LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::used);
        LLD_CHECK_EQ(w.gateway.charged(alice), Money{3150} + dollars(12));
        LLD_CHECK_EQ(w.checkout.submit(request, empty).status, SubmitStatus::duplicate);
        LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::used);
    }
}

// The same key with other coupons is another request, and is refused.
LLD_TEST(ac_6_13_the_same_key_with_other_coupons_is_refused) {
    World w;
    Cart cart = cart_of({{kettle, 1}});
    static_cast<void>(w.place("k-1", alice, cart, {"TAKE3"}));
    Cart other = cart_of({{kettle, 1}});
    const SubmitRequest changed{RequestKey("k-1"), alice, Money{3200}, {"TAKE1"}};
    LLD_CHECK_EQ(w.checkout.submit(changed, other).status, SubmitStatus::key_reused);
    LLD_CHECK_EQ(w.coupons.use("TAKE1", alice), CouponUse::unused);
}

// Alice sees SAVE10 applied in two tabs, and orders from the first. The
// second tab's total (with SAVE10) no longer matches: it is refused, and
// its quote says why.
LLD_TEST(ac_6_14_a_coupon_taken_meanwhile_changes_the_total_and_refuses_the_order) {
    World w;
    Cart first = cart_of({{kettle, 1}});
    Cart second = cart_of({{mug, 1}});
    const Money shown = w.with(second, {"SAVE10"}).total;
    LLD_CHECK_EQ(shown, Money{1080});
    static_cast<void>(w.place("k-1", alice, first, {"SAVE10"}));
    const SubmitResult result = w.checkout.submit({RequestKey("k-2"), alice, shown, {"SAVE10"}}, second);
    LLD_CHECK_EQ(result.status, SubmitStatus::price_changed);
    LLD_CHECK_EQ(result.quote.total, dollars(12));
    LLD_CHECK_EQ(result.quote.rejected.at(0).reason, CouponRefusal::already_used);
}

// Coupons that make no sense are refused when added.
LLD_TEST(ac_6_15_a_coupon_that_makes_no_sense_is_refused_when_added) {
    CouponBook book;
    LLD_CHECK_THROWS(book.add({" \t", PercentOff{10}, Money{}, false}), std::invalid_argument);
    LLD_CHECK_THROWS(book.add({"P0", PercentOff{0}, Money{}, false}), std::invalid_argument);
    LLD_CHECK_THROWS(book.add({"P101", PercentOff{101}, Money{}, false}), std::invalid_argument);
    LLD_CHECK_THROWS(book.add({"A0", AmountOff{Money{}}, Money{}, false}), std::invalid_argument);
    LLD_CHECK_THROWS(book.add({"MIN", AmountOff{Money{1}}, Money{-1}, false}), std::invalid_argument);
    book.add({"P100", PercentOff{100}, Money{}, false});
    book.add({"P1", PercentOff{1}, Money{}, false});
    LLD_CHECK(book.find("p100") != nullptr);
    LLD_CHECK(book.find("P0") == nullptr);
}

// The book itself: a hold is all or nothing, once per order, and settled
// once. A code that is unknown, entered twice, or not free is a bug in
// the caller (the Pricer refuses those) and throws, changing nothing.
LLD_TEST(ac_6_16_the_coupon_book_holds_all_or_nothing_and_settles_once) {
    World w;
    const OrderId order("order-1");
    LLD_CHECK_THROWS(w.coupons.reserve(order, alice, {"SAVE10", "NOPE"}), std::logic_error);
    LLD_CHECK_THROWS(w.coupons.reserve(order, alice, {"SAVE10", "save10"}), std::logic_error);
    LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::unused);
    LLD_CHECK_THROWS(w.coupons.commit(order), std::logic_error);  // no hold was made
    w.coupons.reserve(order, alice, {"SAVE10", "TAKE3"});
    LLD_CHECK_THROWS(w.coupons.reserve(order, alice, {"TAKE1"}), std::logic_error);
    LLD_CHECK_THROWS(w.coupons.reserve(OrderId("order-2"), alice, {"TAKE1", "TAKE3"}), std::logic_error);
    LLD_CHECK_EQ(w.coupons.use("TAKE1", alice), CouponUse::unused);
    w.coupons.commit(order);
    LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::used);
    LLD_CHECK_EQ(w.coupons.use("TAKE3", alice), CouponUse::used);
    LLD_CHECK_THROWS(w.coupons.commit(order), std::logic_error);
    LLD_CHECK_THROWS(w.coupons.release(order), std::logic_error);
    w.coupons.reserve(OrderId("order-3"), alice, {});  // an order with no coupons
    w.coupons.release(OrderId("order-3"));
    w.coupons.reserve(OrderId("order-4"), bob, {"save10"});
    w.coupons.release(OrderId("order-4"));
    LLD_CHECK_EQ(w.coupons.use("SAVE10", bob), CouponUse::unused);
    LLD_CHECK_EQ(w.coupons.use("SAVE10", alice), CouponUse::used);
}
// [/snippet:coupon-tests]

// [snippet:random-test]
// Random carts, coupons, customers, price changes, repeated presses, lost
// answers of both kinds, declines, and retries. After every step, no unit
// of stock is made or lost, reserved and sold stock match the orders, and
// each customer's use of each coupon matches their orders: held by at most
// one waiting order, used by at most one paid order, and never both.
// At the end, once every answer arrives, each customer was charged
// exactly the totals of their paid orders.
LLD_TEST(inv_stock_coupons_and_money_add_up) {
    std::mt19937 random(2026);
    // pick(n) is a random number from 0 to n - 1. A fixed seed makes each
    // run the same, so a failure can be repeated.
    auto pick = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    World w;
    const std::vector<Sku> skus{tea, mug, kettle, spoon};
    std::map<Sku, int> received{{tea, 10}, {mug, 5}, {kettle, 2}, {spoon, 20}};
    for (const Sku& sku : skus) {
        w.inventory.receive(sku, 200);
        received[sku] += 200;
    }
    const std::vector<CustomerId> customers{alice, bob, CustomerId("carol"), CustomerId("dave")};
    w.gateway.decline(customers[3]);
    const std::vector<std::string> codes{"SAVE10", "save20 ", "TAKE3", "TAKE1", "WELCOME15", "TAKE5", "nope"};
    const std::vector<std::string> real{"SAVE10", "SAVE20", "TAKE3", "TAKE1", "WELCOME15", "TAKE5"};
    std::vector<OrderId> placed;
    std::vector<SubmitRequest> sent;

    for (int step = 0; step < 3000; ++step) {
        switch (pick(6)) {
            case 0:
            case 1: {
                Cart cart;
                for (int i = 0; i < 1 + pick(3); ++i) static_cast<void>(cart.add(skus[static_cast<std::size_t>(pick(4))], 1 + pick(4)));
                std::vector<std::string> entered;
                for (int i = pick(4); i > 0; --i) entered.push_back(codes[static_cast<std::size_t>(pick(7))]);
                const CustomerId& customer = customers[static_cast<std::size_t>(pick(4))];
                const SubmitRequest request{RequestKey("k-" + std::to_string(step)), customer,
                                            pick(8) == 0 ? Money{1} : w.pricer.quote(cart, customer, entered).total,
                                            entered};
                if (pick(4) == 0) w.gateway.fail_next(pick(2) == 1);
                const SubmitResult result = w.checkout.submit(request, cart);
                if (result.status == SubmitStatus::placed) placed.push_back(result.order->id());
                sent.push_back(request);
                break;
            }
            case 2:
                if (!sent.empty()) {  // a repeat of an earlier press
                    Cart empty;
                    const SubmitResult result = w.checkout.submit(sent[static_cast<std::size_t>(pick(static_cast<int>(sent.size())))], empty);
                    LLD_CHECK(result.status != SubmitStatus::placed);
                }
                break;
            case 3:
                w.catalog.set_price(skus[static_cast<std::size_t>(pick(4))], Money{100 * (1 + pick(40))});
                break;
            case 4:
                if (pick(3) == 0) w.gateway.fail_next(pick(2) == 1);
                static_cast<void>(w.checkout.retry_payments());
                break;
            case 5: w.gateway.fail_next(pick(2) == 1); break;
        }
        // Work out from the orders alone what should be reserved and sold,
        // and compare with the inventory's own piles.
        std::map<Sku, int> reserved;
        std::map<Sku, int> sold;
        for (const OrderId& id : placed) {
            const Order* order = w.checkout.find(id);
            for (const PricedLine& line : order->quote().lines) {
                if (order->status() == OrderStatus::awaiting_payment) reserved[line.sku] += line.quantity;
                if (order->status() == OrderStatus::paid) sold[line.sku] += line.quantity;
            }
        }
        for (const Sku& sku : skus) {
            LLD_CHECK_EQ(w.inventory.available(sku) + w.inventory.reserved(sku) + w.inventory.sold(sku), received[sku]);
            LLD_CHECK_EQ(w.inventory.reserved(sku), reserved[sku]);
            LLD_CHECK_EQ(w.inventory.sold(sku), sold[sku]);
        }
        // Per customer and code: how many waiting and paid orders applied it.
        std::map<std::pair<CustomerId, std::string>, std::pair<int, int>> applied;
        for (const OrderId& id : placed) {
            const Order* order = w.checkout.find(id);
            for (const AppliedCoupon& coupon : order->quote().coupons) {
                auto& [waiting, paid] = applied[{order->customer(), coupon.code}];
                if (order->status() == OrderStatus::awaiting_payment) ++waiting;
                if (order->status() == OrderStatus::paid) ++paid;
            }
        }
        for (const CustomerId& customer : customers) {
            for (const std::string& code : real) {
                const auto [waiting, paid] = applied[{customer, code}];
                LLD_CHECK(waiting + paid <= 1);
                // A chained ?: paid wins, then waiting, else unused.
                const CouponUse expected = paid == 1      ? CouponUse::used
                                           : waiting == 1 ? CouponUse::held
                                                          : CouponUse::unused;
                LLD_CHECK_EQ(w.coupons.use(code, customer), expected);
            }
        }
    }

    w.gateway.fail_next(true);
    w.gateway.fail_next(false);  // a failure set and not used is replaced, not queued
    // Retry until nothing waits: the planned failure is used by the first
    // charge, so this ends.
    while (w.checkout.retry_payments() != 0) {
    }
    std::map<CustomerId, Money> paid;
    for (const OrderId& id : placed) {
        const Order* order = w.checkout.find(id);
        if (order->status() == OrderStatus::paid) paid[order->customer()] = paid[order->customer()] + order->total();
    }
    for (const CustomerId& customer : customers) LLD_CHECK_EQ(w.gateway.charged(customer), paid[customer]);
    LLD_CHECK(placed.size() > 100);
    std::size_t with_coupons = 0;  // the run must really exercise coupons
    for (const OrderId& id : placed) with_coupons += w.checkout.find(id)->quote().coupons.empty() ? 0U : 1U;
    LLD_CHECK(with_coupons > 30);
}
// [/snippet:random-test]
