#include "before.hpp"

namespace before {

// [snippet:instance]
// Hands back the one Config, creating it on the first call.
Config& Config::instance() {
    // A function-local static: created the first time control passes
    // here, once, even if several threads arrive at the same time.
    // Unlike an ordinary local variable, it is not destroyed when the
    // function returns: it lives until after main returns. Later calls
    // skip the creation and reuse the same object. instance() is a member
    // of Config, so it is allowed to call the private constructor.
    static Config config;
    // Returning a reference to a local would normally dangle; here it is
    // safe, because a static local outlives every call.
    return config;
}
// [/snippet:instance]

// [snippet:before-total]
// Prices a cart with whatever settings the singleton holds at the moment
// of the call. Nothing in the parameter list shows that dependency.
int total_cents(const Cart& cart) {
    // A reference to the settings inside the one Config, not a copy: a
    // load() anywhere in the program before this call changes the answer.
    const ShopSettings& settings = Config::instance().settings();  // hidden input
    // Add up price times quantity for every line of the cart.
    int subtotal = 0;
    for (const Line& line : cart) {
        subtotal += line.unit_cents * line.quantity;
    }
    // Tax, rounded to the nearest cent. Integer division drops the
    // fraction, so adding 50 (half of 100) first rounds halves up: at 19%,
    // 2499 * 19 = 47481, and (47481 + 50) / 100 is 475, not 474.
    const int tax = (subtotal * settings.tax_percent + 50) / 100;
    // `?:` picks 0 (free shipping) once the subtotal reaches the
    // threshold, and the normal shipping charge below it.
    const int shipping =
        subtotal >= settings.free_shipping_from_cents ? 0 : settings.shipping_cents;
    return subtotal + tax + shipping;
}
// [/snippet:before-total]

}  // namespace before
