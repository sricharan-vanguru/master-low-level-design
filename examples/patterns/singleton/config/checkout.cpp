#include "checkout.hpp"

// [snippet:price]
// The same arithmetic as before::total_cents, step by step into a Receipt.
// The only difference is where the settings come from: settings_, the copy
// this checkout was built with, instead of a global object.
Receipt Checkout::price(const Cart& cart) const {
    Receipt receipt;  // every amount starts at 0
    // int cents are enough for a shop basket. A system that adds up large
    // amounts would use std::int64_t or check for overflow.
    for (const Line& line : cart) {
        receipt.subtotal_cents += line.unit_cents * line.quantity;
    }
    // Tax rounded to the nearest cent: adding 50 before the integer
    // division by 100 rounds halves up instead of always rounding down.
    receipt.tax_cents = (receipt.subtotal_cents * settings_.tax_percent + 50) / 100;
    // Free shipping (0) from the threshold up, the normal charge below it.
    receipt.shipping_cents = receipt.subtotal_cents >= settings_.free_shipping_from_cents
                                 ? 0
                                 : settings_.shipping_cents;
    receipt.total_cents = receipt.subtotal_cents + receipt.tax_cents + receipt.shipping_cents;
    return receipt;
}
// [/snippet:price]
