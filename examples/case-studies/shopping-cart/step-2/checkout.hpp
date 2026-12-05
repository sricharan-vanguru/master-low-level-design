#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "cart.hpp"
#include "coupon_book.hpp"
#include "ids.hpp"
#include "inventory.hpp"
#include "money.hpp"
#include "order.hpp"
#include "payment.hpp"
#include "pricing.hpp"

namespace shop {

// [snippet:submit-types]
// What the checkout page sends when the customer presses "Place order".
// The page makes a new key each time it shows the button; a second press,
// or the browser sending the request again, carries the same key.
struct SubmitRequest {
    RequestKey key;
    CustomerId customer;
    Money expected_total;                // the total the customer was shown
    std::vector<std::string> coupons{};  // new in step 2: the codes as typed, in order
};

enum class SubmitStatus {
    placed,               // a new order: read its status for the payment
    duplicate,            // this key placed an order already: here it is
    key_reused,           // this key was used for another request
    empty_cart,           // nothing to order
    unavailable_product,  // a line's product is no longer sold
    price_changed,        // the total is not the one the customer saw
    out_of_stock,         // see short_skus
};

// The whole answer to submit. Only some members mean something for each
// status, as the comments say.
struct SubmitResult {
    SubmitStatus status = SubmitStatus::empty_cart;
    // std::optional: either holds an Order or holds nothing. A copy, so
    // that it stays valid whatever happens to the checkout later.
    std::optional<Order> order;  // a copy, for placed and duplicate
    Quote quote;                 // the cart priced now, for the refusals
    std::vector<Sku> short_skus;  // for out_of_stock
};
// [/snippet:submit-types]

// [snippet:checkout]
// Turns a cart into an order: prices it with its coupons, checks it
// against what the customer saw, reserves the stock and the coupons,
// records the order, then charges. Step 2 adds the coupon book: the
// coupons an order applied are held with its stock, marked used when it
// is paid, and freed when the payment is declined.
// Holds references to the pricer, the inventory, the coupon book, and the
// gateway, which must outlive it, and owns the orders. Not thread-safe:
// one request at a time.
class Checkout {
public:
    // Keeps the addresses of its four collaborators; owns none of them.
    Checkout(const Pricer& pricer, Inventory& inventory, CouponBook& coupons, PaymentGateway& gateway)
        : pricer_(&pricer), inventory_(&inventory), coupons_(&coupons), gateway_(&gateway) {}

    // Places an order for the cart, and empties the cart once the order
    // exists. A refusal changes nothing and does not use up the key.
    // Throws std::logic_error if the gateway reports a conflict (a bug; the
    // order then exists and waits), and lets std::bad_alloc through.
    [[nodiscard]] SubmitResult submit(const SubmitRequest& request, Cart& cart);
    // Charges again every order whose payment had no answer. Returns how
    // many still have none.
    std::size_t retry_payments();

    // The order, or nullptr for an unknown id. It points at the checkout's
    // own order, so a later retry_payments can change what it shows.
    [[nodiscard]] const Order* find(const OrderId& id) const;
    // The ids of the orders whose payment has no answer yet, in id order.
    [[nodiscard]] std::vector<OrderId> awaiting_payment() const;

private:
    // What a key was first used for, so that a repeat can be told apart
    // from a different request under the same key.
    struct Attempt {
        CustomerId customer;
        Money expected_total;
        std::vector<std::string> coupons;  // as sent: a repeat sends the same
        OrderId order;
    };

    // Asks the gateway for the order's total and moves the order, its
    // stock, and its coupons to match the answer. Safe to call again for an
    // order that waits.
    void charge(Order& order);

    const Pricer* pricer_;
    Inventory* inventory_;
    CouponBook* coupons_;
    PaymentGateway* gateway_;
    std::map<RequestKey, Attempt> attempts_;
    std::map<OrderId, Order> orders_;
    int next_number_ = 1001;  // the number in the next order id: "order-1001"
};
// [/snippet:checkout]

}  // namespace shop
