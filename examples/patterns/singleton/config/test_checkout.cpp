#include <stdexcept>
#include <string>
#include <type_traits>

#include "before.hpp"
#include "cart.hpp"
#include "checkout.hpp"
#include "lld_test.hpp"
#include "settings.hpp"

namespace {
const Cart cart{{"book", 1999, 1}, {"pen", 250, 2}};  // a subtotal of 24.99

std::string error_of(const std::string& text) {
    try {
        parse_settings(text);
    } catch (const std::invalid_argument& error) {
        return error.what();
    }
    return "parsed";
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) records a
// failure, printing both values, if they are not equal. They come from the
// site's small test header, lld_test.hpp. `cart` is defined once at the top
// of this file: a book at 19.99 and two pens at 2.50, a subtotal of 24.99.
//
// The answer depends on state that is not in the call.
// Sets up: the Config as it is when this test starts (the defaults, 20%
// tax, if no earlier test changed it). Proves: the very same call,
// total_cents(cart), returns two different totals (34.98, then 29.98)
// once someone, anywhere, loads different settings into the singleton.
LLD_TEST(before_the_same_call_gives_different_answers) {
    const int with_defaults = before::total_cents(cart);
    before::Config::instance().load("tax_percent = 0\n");  // a test of tax-free orders
    const int tax_free = before::total_cents(cart);
    LLD_CHECK(with_defaults != tax_free);

    // Nothing undoes the load. Every test that runs after this one in the
    // same process would see tax_percent = 0, so the test must restore the
    // defaults by hand, and must not throw before it does.
    // Loading empty text gives ShopSettings{}, the defaults, which is only
    // right if the Config held the defaults when the test started.
    before::Config::instance().load("");
    LLD_CHECK_EQ(before::total_cents(cart), with_defaults);
}

// `&` takes the address of the object instance() returns. Two calls giving
// the same address means both returned the very same Config, not two
// equal copies.
LLD_TEST(before_there_is_only_ever_one) {
    LLD_CHECK(&before::Config::instance() == &before::Config::instance());
}
// [/snippet:before-tests]

// [snippet:tests]
// Each test below makes its own Checkout from its own ShopSettings, so no
// test can see another's settings, and they can run in any order. `cart`
// is the file's shared cart, which no test changes: a subtotal of 24.99.

// static_assert is checked by the compiler, not when the tests run: this
// file does not compile if Checkout ever gains a constructor that takes
// no settings.
static_assert(!std::is_default_constructible_v<Checkout>);  // the settings are required

// ShopSettings{.tax_percent = 10, .shipping_cents = 300} uses designated
// initializers (C++20): it names the members it sets, in declaration order,
// and every member it does not name keeps its default. Here free shipping
// still starts at 50.00, so the 24.99 cart pays the 3.00 shipping. Tax is
// (2499 * 10 + 50) / 100 = 250, and the total 2499 + 250 + 300 = 3049.
LLD_TEST(a_checkout_uses_the_settings_it_was_given) {
    const Checkout checkout{ShopSettings{.tax_percent = 10, .shipping_cents = 300}};
    const Receipt expected{.subtotal_cents = 2499,
                           .tax_cents = 250,
                           .shipping_cents = 300,
                           .total_cents = 3049};
    LLD_CHECK(checkout.price(cart) == expected);
}

// Two checkouts with different settings exist at the same time, which the
// singleton made impossible. Pricing one does not affect the other:
// (2499 * 20 + 50) / 100 = 500 cents of tax, and 0 at 0%.
LLD_TEST(two_checkouts_with_different_settings_live_side_by_side) {
    const Checkout taxed{ShopSettings{.tax_percent = 20}};
    const Checkout tax_free{ShopSettings{.tax_percent = 0}};
    LLD_CHECK_EQ(taxed.price(cart).tax_cents, 500);
    LLD_CHECK_EQ(tax_free.price(cart).tax_cents, 0);
}

// The boundary, checked from both sides with the 2499-cent cart: a
// threshold of exactly 2499 gives free shipping (the comparison is >=),
// and one cent more, 2500, charges the default 499.
LLD_TEST(shipping_is_free_from_the_threshold_up) {
    const Checkout checkout{ShopSettings{.free_shipping_from_cents = 2499}};
    LLD_CHECK_EQ(checkout.price(cart).shipping_cents, 0);
    const Checkout stricter{ShopSettings{.free_shipping_from_cents = 2500}};
    LLD_CHECK_EQ(stricter.price(cart).shipping_cents, 499);
}

// The parser is tested with plain strings, no file and no shared object.
// The text has a comment line, a blank line, and a line with spaces around
// it and a Windows-style "\r" at the end; only tax_percent changes, and the
// other two settings keep their defaults. Empty text gives all defaults.
LLD_TEST(parse_reads_settings_and_keeps_defaults_for_the_rest) {
    const ShopSettings settings = parse_settings("# comment\n\n  tax_percent = 7  \r\n");
    const ShopSettings expected{.tax_percent = 7};
    LLD_CHECK(settings == expected);
    LLD_CHECK(parse_settings("") == ShopSettings{});
}

// error_of (a helper at the top of this file) calls parse_settings and
// returns the message of the std::invalid_argument it throws, or "parsed"
// if it throws nothing. One check per kind of mistake: an unknown name, a
// value that is not a whole number (on line 2, after an empty first line),
// a value out of range, a line with no '=', and an empty value.
LLD_TEST(parse_names_the_line_of_each_kind_of_mistake) {
    LLD_CHECK_EQ(error_of("tax = 7"), std::string{"line 1: unknown setting 'tax'"});
    LLD_CHECK_EQ(error_of("\ntax_percent = 7%"), std::string{"line 2: '7%' is not a whole number"});
    LLD_CHECK_EQ(error_of("tax_percent = 120"),
                 std::string{"line 1: tax_percent must be between 0 and 100"});
    LLD_CHECK_EQ(error_of("tax_percent 7"), std::string{"line 1: expected name = value"});
    LLD_CHECK_EQ(error_of("shipping_cents ="), std::string{"line 1: '' is not a whole number"});
}
// [/snippet:tests]
