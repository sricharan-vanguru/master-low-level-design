// CPP-13 example: the same prices through both forms.
//
// Ownership: main owns both checkouts.
// Thread safety: single-threaded.
#include "pricing.hpp"

#include <iostream>
#include <vector>

using lld::templates::Checkout;
using lld::templates::HalfPrice;
using lld::templates::PercentOff;
using lld::templates::rule_from_config;
using lld::templates::RuntimeCheckout;
using lld::templates::total_price;

int main() {
    // [snippet:usage]
    // Runtime: the rule comes from configuration and can change later.
    // rule_from_config returns a new unique_ptr, handed straight to the
    // checkout, which owns the rule from then on.
    RuntimeCheckout till(rule_from_config("percent-off:10"));
    till.scan(1200);
    till.scan(850);
    // 1200 * 90 / 100 = 1080 and 850 * 90 / 100 = 765, so this prints 1845.
    std::cout << "runtime, 10% off: " << till.total() << '\n';
    // Same checkout, same items, new rule: the old PercentOff is deleted
    // when set_rule replaces it, and the total becomes 1200 + 850 = 2050.
    till.set_rule(rule_from_config("none"));
    std::cout << "runtime, no discount: " << till.total() << '\n';

    // Compile time: the rule's type is part of the checkout's type.
    // HalfPrice{} makes a HalfPrice object (it has no data to set).
    // 1200 / 2 + 850 / 2 = 600 + 425 = 1025.
    Checkout<HalfPrice> sale(HalfPrice{});
    sale.scan(1200);
    sale.scan(850);
    std::cout << "template, half price: " << sale.total() << '\n';

    // The function template accepts any type that satisfies the concept,
    // including the runtime form's classes.
    // Below, PercentOff(10) is a temporary object that lives until the end of
    // that statement, long enough for total_price to use it. No pointer needed.
    const std::vector<int> prices{1200, 850};
    std::cout << "template, 10% off: " << total_price(prices, PercentOff(10)) << '\n';
    // [/snippet:usage]
}
