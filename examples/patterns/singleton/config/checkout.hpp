#pragma once

#include "cart.hpp"
#include "settings.hpp"

// [snippet:checkout]
// The result of pricing one cart, every amount in cents. Returning all
// four parts (not just the total) lets the caller print them and lets a
// test check each one. The compiler-written == compares all four.
struct Receipt {
    int subtotal_cents = 0;
    int tax_cents = 0;
    int shipping_cents = 0;
    int total_cents = 0;

    bool operator==(const Receipt&) const = default;
};

// Prices carts with the settings it was given, and no others.
// The dependency the singleton hid is now a constructor parameter: there
// is no constructor without settings, so a Checkout cannot exist until
// someone decides which settings it uses.
class Checkout final {
public:
    // `explicit` stops a bare ShopSettings from silently turning into a
    // Checkout. The settings arrive by value and are copied into settings_,
    // so the checkout owns its own copy and does not depend on how long
    // the caller's settings live.
    explicit Checkout(ShopSettings settings) : settings_{settings} {}

    // Prices one cart. `const`: pricing never changes the checkout, so the
    // same cart priced twice on the same checkout gives the same receipt.
    Receipt price(const Cart& cart) const;
    const ShopSettings& settings() const { return settings_; }

private:
    ShopSettings settings_;  // a copy: small, and cannot change under us
};
// [/snippet:checkout]
