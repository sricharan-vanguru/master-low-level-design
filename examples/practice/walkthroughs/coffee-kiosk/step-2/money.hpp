#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace kiosk {

// [snippet:money]
// A price in cents. Never a double: 0.1 + 0.2 is not exactly 0.3 in binary
// floating point, and a till that is out by a cent at the end of the day is
// a bug someone has to explain. Whole cents add and multiply exactly.
struct Money {
    std::int64_t cents = 0;

    // "= default" compares the cents, so two prices are equal when their
    // cents are, and < means "cheaper than".
    friend constexpr auto operator<=>(const Money&, const Money&) = default;
    friend constexpr Money operator+(Money a, Money b) { return {a.cents + b.cents}; }
    friend constexpr Money operator-(Money a, Money b) { return {a.cents - b.cents}; }
    // A unit price times a quantity, for example 4.50 * 3 = 13.50.
    friend constexpr Money operator*(Money price, int count) { return {price.cents * count}; }
    constexpr Money& operator+=(Money other) {
        cents += other.cents;
        return *this;
    }
};

[[nodiscard]] constexpr Money cents(std::int64_t count) { return {count}; }

// "4.50", or "-0.90" for a negative amount.
[[nodiscard]] inline std::string to_string(Money money) {
    const std::int64_t magnitude = money.cents < 0 ? -money.cents : money.cents;
    std::string fraction = std::to_string(magnitude % 100);
    if (fraction.size() < 2) fraction.insert(0, "0");  // 5 cents is ".05", not ".5"
    return (money.cents < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." + fraction;
}
// [/snippet:money]

}  // namespace kiosk
