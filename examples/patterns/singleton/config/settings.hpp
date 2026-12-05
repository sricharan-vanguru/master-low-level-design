#pragma once

#include <string_view>

// [snippet:settings]
// The shop's settings, as plain data. Amounts are in cents.
// No singleton, no file reading, no behaviour: just three numbers that can
// be copied, compared, and passed around like any value. The `= ...` after
// each member is its default, used whenever a ShopSettings is made without
// a value for that member: ShopSettings{} is 20% tax, 4.99 shipping, and
// free shipping from 50.00.
struct ShopSettings {
    int tax_percent = 20;
    int shipping_cents = 499;
    int free_shipping_from_cents = 5000;

    // `= default` asks the compiler to write ==, comparing the members one
    // by one. The tests use it to compare whole settings in one check.
    bool operator==(const ShopSettings&) const = default;
};

// Reads "name = value" lines; blank lines and lines starting with '#' are
// skipped, and a setting that is not given keeps its default. Throws
// std::invalid_argument, naming the line, for an unknown name, a value
// that is not a whole number, or a value out of range.
// A free function with no hidden state: the same text always gives the
// same settings, so it can be tested with nothing but a string. The text is
// a std::string_view, a read-only view of characters owned by the caller.
ShopSettings parse_settings(std::string_view text);
// [/snippet:settings]
