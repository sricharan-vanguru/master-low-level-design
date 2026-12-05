#include <iostream>
#include <stdexcept>
#include <string_view>

#include "before.hpp"
#include "cart.hpp"
#include "checkout.hpp"
#include "settings.hpp"

namespace {
// Stands in for the contents of shop.conf.
constexpr std::string_view shop_conf =
    "# shop.conf\n"
    "tax_percent = 19\n"
    "shipping_cents = 499\n";

void print(std::string_view shop, const Receipt& receipt) {
    std::cout << shop << ": subtotal " << money(receipt.subtotal_cents) << ", tax "
              << money(receipt.tax_cents) << ", shipping " << money(receipt.shipping_cents)
              << ", total " << money(receipt.total_cents) << '\n';
}
}  // namespace

int main() {
    const Cart cart{{"book", 1999, 1}, {"pen", 250, 2}};

    // [snippet:before-usage]
    // Two steps that must happen in this order, and nothing in the code
    // says so: first fill the one Config from the settings text (19% tax,
    // 4.99 shipping), then price the cart, which reads that Config.
    before::Config::instance().load(shop_conf);
    std::cout << "before: total " << money(before::total_cents(cart)) << '\n';
    // [/snippet:before-usage]

    // [snippet:usage]
    // main is the one place that reads the settings and decides who gets them.
    // parse_settings returns a temporary ShopSettings; the Checkout copies
    // it into its own member, so nothing dangles when the temporary is gone.
    const Checkout checkout{parse_settings(shop_conf)};
    print("shop", checkout.price(cart));

    // A second shop in the same program, with its own settings.
    // Here "\n" ends each line: 20% tax and free shipping from 20.00, with
    // shipping_cents left at its default of 499.
    const Checkout outlet{parse_settings("tax_percent = 20\nfree_shipping_from_cents = 2000\n")};
    print("outlet", outlet.price(cart));

    // Bad settings text: line 2 names a setting that does not exist, so
    // parse_settings throws std::invalid_argument, and the catch prints its
    // message (what()), which names the line.
    try {
        parse_settings("tax_percent = 19\ntax = 7\n");
    } catch (const std::invalid_argument& error) {
        std::cout << "error: " << error.what() << '\n';
    }
    // [/snippet:usage]
}
