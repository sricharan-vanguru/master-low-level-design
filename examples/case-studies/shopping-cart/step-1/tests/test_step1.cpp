// Step 1: the cart, pricing with promotions, placing an order, repeats
// and lost payment answers, and order transitions. Tests are named after
// the acceptance criteria on the CS-08 page.

#include <cstddef>
#include <map>
#include <memory>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cart.hpp"
#include "catalog.hpp"
#include "checkout.hpp"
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
// A shop with four products, stock, the two promotions, and a fake
// payment provider. Members are declared in the order they are needed:
// the pricer reads the catalog, and the checkout uses all of them.
struct World {
    Catalog catalog;
    Inventory inventory;
    FakeGateway gateway;
    Pricer pricer;
    Checkout checkout;

    explicit World(std::vector<std::unique_ptr<Promotion>> promotions = shop_promotions())
        : pricer(stocked(catalog, inventory), std::move(promotions)), checkout(pricer, inventory, gateway) {}

    // Fills the catalog and the stock, then hands the catalog to the pricer.
    // Called in the initializer list, so the shop is stocked before the
    // pricer and the checkout are built.
    static const Catalog& stocked(Catalog& catalog, Inventory& inventory) {
        catalog.add({tea, "Tea", Money{450}});
        catalog.add({mug, "Mug", dollars(12)});
        catalog.add({kettle, "Kettle", dollars(35)});
        catalog.add({spoon, "Spoon", dollars(2)});
        inventory.receive(tea, 10);
        inventory.receive(mug, 5);
        inventory.receive(kettle, 2);
        inventory.receive(spoon, 20);
        return catalog;
    }

    // Prices the cart, and places it at the total a customer would be shown.
    SubmitResult place(const std::string& key, const CustomerId& customer, Cart& cart) {
        return checkout.submit({RequestKey(key), customer, pricer.quote(cart).total}, cart);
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
    std::vector<std::unique_ptr<Promotion>> with_null;
    with_null.push_back(nullptr);
    LLD_CHECK_THROWS(Pricer(catalog, std::move(with_null)), std::invalid_argument);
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

// [snippet:random-test]
// Random carts, customers, price changes, repeated presses, lost answers
// of both kinds, declines, and retries. After every step, no unit of
// stock is made or lost, and reserved and sold stock match the orders.
// At the end, once every answer arrives, each customer was charged
// exactly the totals of their paid orders.
LLD_TEST(inv_stock_and_money_add_up) {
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
    std::vector<OrderId> placed;
    std::vector<SubmitRequest> sent;

    for (int step = 0; step < 3000; ++step) {
        switch (pick(6)) {
            case 0:
            case 1: {
                Cart cart;
                for (int i = 0; i < 1 + pick(3); ++i) static_cast<void>(cart.add(skus[static_cast<std::size_t>(pick(4))], 1 + pick(4)));
                const SubmitRequest request{RequestKey("k-" + std::to_string(step)),
                                            customers[static_cast<std::size_t>(pick(4))],
                                            pick(8) == 0 ? Money{1} : w.pricer.quote(cart).total};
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
}
// [/snippet:random-test]
