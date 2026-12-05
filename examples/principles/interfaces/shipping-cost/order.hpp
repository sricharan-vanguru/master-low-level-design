#pragma once

#include <optional>
#include <vector>

#include "parcel.hpp"
#include "shipping_rate.hpp"

// [snippet:order]
// An order knows its items and where it goes. It does not know how it will
// be shipped, so the customer can change that at any time.
// There are no subclasses and no virtual functions: one Order type for
// every way of shipping.
class Order {
public:
    // abroad true: the order goes to another country. `explicit` stops a
    // bool from quietly turning into an Order.
    explicit Order(bool abroad) : abroad_{abroad} {}

    // Throws std::invalid_argument for a quantity below 1 or a negative
    // price or weight.
    void add(const Item& item);

    // Sums over the items, each price or weight times its quantity.
    [[nodiscard]] int goods_cents() const;
    [[nodiscard]] int weight_grams() const;
    // The three facts a rate needs, copied into a small Parcel value. The
    // braces fill Parcel's fields in order: weight, goods value, abroad.
    // A rate gets this, not the Order, so it cannot see or change the items.
    [[nodiscard]] Parcel parcel() const { return {weight_grams(), goods_cents(), abroad_}; }

private:
    std::vector<Item> items_;
    bool abroad_;
};

// A price for one order with one rate: the goods, the shipping, and their
// sum. A plain value that holds no references to the order or the rate.
struct Quote {
    int goods_cents = 0;
    int shipping_cents = 0;
    [[nodiscard]] int total_cents() const { return goods_cents + shipping_cents; }
};

// Programs to the interface: works with every rate, including ones not
// written yet. Empty if the rate cannot ship this order.
// Both arguments are borrowed for the call only (const references); the
// returned Quote is a copy of the numbers.
[[nodiscard]] std::optional<Quote> quote(const Order& order, const ShippingRate& rate);
// [/snippet:order]
