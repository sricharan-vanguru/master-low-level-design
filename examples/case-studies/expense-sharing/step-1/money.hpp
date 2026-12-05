#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace expenses {

// [snippet:money]
// An amount in cents. Never a double: 0.1 + 0.2 is not 0.3 in binary
// floating point, and a group's balances must add up to exactly zero.
// Negative amounts are allowed, because a balance can be negative.
struct Money {
    std::int64_t cents = 0;

    friend constexpr auto operator<=>(const Money&, const Money&) = default;
    friend constexpr Money operator+(Money a, Money b) { return {a.cents + b.cents}; }
    friend constexpr Money operator-(Money a, Money b) { return {a.cents - b.cents}; }
    friend constexpr Money operator-(Money a) { return {-a.cents}; }
    constexpr Money& operator+=(Money other) {
        cents += other.cents;
        return *this;
    }
    constexpr Money& operator-=(Money other) {
        cents -= other.cents;
        return *this;
    }
};

[[nodiscard]] constexpr Money cents(std::int64_t count) { return {count}; }
[[nodiscard]] constexpr Money units(std::int64_t whole) { return {whole * 100}; }

// The largest amount one expense or transfer may have: 10,000,000.00.
// allocate multiplies an amount by a weight. In this step the largest
// weight is a percent, 100, so the product is at most 10^11. Step 2 uses
// exact parts, which can be as big as the amount, as weights, and the cap
// keeps that product (at most 10^18) inside std::int64_t too.
inline constexpr Money max_amount = cents(1'000'000'000);

// "120.00", or "-5.50".
[[nodiscard]] inline std::string to_string(Money money) {
    const std::int64_t magnitude = money.cents < 0 ? -money.cents : money.cents;
    std::string fraction = std::to_string(magnitude % 100);
    if (fraction.size() < 2) fraction.insert(0, "0");  // 5 cents is ".05", not ".5"
    return (money.cents < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." + fraction;
}
// [/snippet:money]

}  // namespace expenses
