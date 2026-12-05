#include "order.hpp"

#include <stdexcept>

void Order::add(const Item& item) {
    if (item.quantity < 1) throw std::invalid_argument("quantity must be at least 1");
    if (item.price_cents < 0 || item.weight_grams < 0) {
        throw std::invalid_argument("price and weight must not be negative");
    }
    items_.push_back(item);
}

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

// [snippet:quote]
// Prices one order with one rate. It does not know which rate it was given:
// rate.cost_cents is a virtual call that runs the real class's version.
std::optional<Quote> quote(const Order& order, const ShippingRate& rate) {
    const Parcel parcel = order.parcel();
    const std::optional<int> shipping = rate.cost_cents(parcel);
    // An empty optional converts to false: the rate cannot ship this order,
    // so there is no quote either.
    if (!shipping) return std::nullopt;
    // *shipping is the cost inside the optional, safe to read after the check.
    return Quote{parcel.goods_cents, *shipping};
}
// [/snippet:quote]
