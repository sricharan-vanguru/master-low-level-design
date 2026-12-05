#include "before.hpp"

namespace before {

int Order::goods_cents() const {
    int cents = 0;
    for (const Item& item : items_) cents += item.price_cents * item.quantity;
    return cents;
}

int Order::weight_grams() const {
    int grams = 0;
    for (const Item& item : items_) grams += item.weight_grams * item.quantity;
    return grams;
}

// [snippet:before-impl]
// The tariffs, one override per class. started_kg_above(grams, limit)
// counts the whole or part kilograms above the limit, so 2300 g is 1 kg
// above 2000 g and 2000 g is 0. Prices are in cents: 450 is 4.50.
// Post: 4.50, plus 1.50 for each started kilogram above 2 kg.
int Order::shipping_cents() const { return 450 + 150 * started_kg_above(weight_grams(), 2000); }

// Courier: 9.90, plus 0.80 for each started kilogram above 10 kg.
int ExpressOrder::shipping_cents() const { return 990 + 80 * started_kg_above(weight_grams(), 10000); }

// Order::shipping_cents() names the base class's version directly, so this
// calls the post price, not this override again (which would loop forever).
// Abroad by post costs twice the home price.
int InternationalOrder::shipping_cents() const { return 2 * Order::shipping_cents(); }

// The same trick one level up: the courier price, plus 12.00 for abroad.
int InternationalExpressOrder::shipping_cents() const { return ExpressOrder::shipping_cents() + 1200; }

// Free once the goods reach 50.00 (5000 cents), otherwise the post price.
// The offer is welded to post: making it work for the courier means
// writing another class with the same line in it.
int FreeShippingOrder::shipping_cents() const {
    return goods_cents() >= 5000 ? 0 : Order::shipping_cents();
}
// [/snippet:before-impl]

}  // namespace before
