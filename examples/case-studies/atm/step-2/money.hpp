#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace atm {

// [snippet:money]
// An amount in cents. Never a double: a bank adds and subtracts exactly,
// and 0.1 + 0.2 is not 0.3 in binary floating point.
struct Money {
    std::int64_t cents = 0;

    friend constexpr auto operator<=>(const Money&, const Money&) = default;
    friend constexpr Money operator+(Money a, Money b) { return {a.cents + b.cents}; }
    friend constexpr Money operator-(Money a, Money b) { return {a.cents - b.cents}; }
};

[[nodiscard]] constexpr Money dollars(std::int64_t whole) { return {whole * 100}; }

// "120.00", or "-5.50".
[[nodiscard]] inline std::string to_string(Money money) {
    const std::int64_t magnitude = money.cents < 0 ? -money.cents : money.cents;
    std::string cents = std::to_string(magnitude % 100);
    if (cents.size() < 2) cents.insert(0, "0");
    return (money.cents < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." + cents;
}
// [/snippet:money]

}  // namespace atm
