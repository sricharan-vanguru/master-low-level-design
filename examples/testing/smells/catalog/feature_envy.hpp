#pragma once

// Feature envy: two functions that work out an order's total from its
// data, and drift apart; then the total moved to the order.

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace feature_envy {

struct Item {
    std::string name;
    std::int64_t price_cents;
    int quantity;
};

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). Order is bare data: it has no
// functions, so the rule for its total has nowhere to live, and each
// function that needs a total works it out for itself.
struct Order {
    std::vector<Item> items;
    bool member = false;  // members get 10% off
};

// On the receipt. Adds price times quantity for each item, then takes
// off a tenth for a member. total / 10 is integer division, so the
// discount is rounded down: on 1'005 cents it is 100, and the member pays
// 905.
inline std::int64_t receipt_total(const Order& order) {
    std::int64_t total = 0;
    for (const Item& item : order.items) {
        total += item.price_cents * item.quantity;
    }
    if (order.member) {
        total -= total / 10;
    }
    return total;
}

// On the checkout page, written later, by someone else. The same idea,
// written differently, and here is where it goes wrong: total * 9 / 10
// rounds the price down instead of the discount. On 1'005 cents that is
// 9'045 / 10, which is 904, one cent less than the receipt. The two
// agree only when the total is a whole multiple of ten cents.
inline std::int64_t checkout_total(const Order& order) {
    std::int64_t total = 0;
    for (const Item& item : order.items) {
        total += item.quantity * item.price_cents;
    }
    return order.member ? total * 9 / 10 : total;
}
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// The total moved to the data it reads. Order is now a class whose items
// and member flag are private, so outside code can no longer write its
// own version of the total; it has to ask total_cents().
class Order {
public:
    // Takes the items by value and moves them into items_, so a caller
    // who passes a temporary vector pays for no copy.
    Order(std::vector<Item> items, bool member) : items_(std::move(items)), member_(member) {}

    const std::vector<Item>& items() const { return items_; }

    // The one place that knows how an order's total is worked out. The
    // discount is rounded down, as the receipt always did.
    std::int64_t total_cents() const {
        std::int64_t total = 0;
        for (const Item& item : items_) {
            total += item.price_cents * item.quantity;
        }
        // ?: picks the discounted total for a member, the full one
        // otherwise. total / 10 rounds the discount down, as before.
        return member_ ? total - total / 10 : total;
    }

private:
    std::vector<Item> items_;
    bool member_;
};

// Both screens keep their old names, and now both ask the order, so
// they cannot drift apart again.
inline std::int64_t receipt_total(const Order& order) { return order.total_cents(); }
inline std::int64_t checkout_total(const Order& order) { return order.total_cents(); }
// [/snippet:fixed]
}  // namespace fixed

}  // namespace feature_envy
