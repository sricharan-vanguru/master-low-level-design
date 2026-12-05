#pragma once

#include <compare>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace shop {

// [snippet:money]
// An amount in cents. Never a double: a shop adds up prices exactly, and
// 0.10 + 0.20 is not 0.30 in binary floating point. A 64-bit whole number
// of cents holds any amount a shop will meet, and every sum is exact.
// It is a plain value: copy it, compare it, add it; nothing to clean up.
struct Money {
    std::int64_t cents = 0;  // so `Money{}` is zero, and `Money{450}` is 4.50

    // `= default` asks the compiler to write <, <=, ==, and the rest by
    // comparing the members, here just cents.
    friend constexpr auto operator<=>(const Money&, const Money&) = default;
    // friend: written inside the struct, called as `a + b`. Each one makes
    // a new Money and changes neither argument.
    friend constexpr Money operator+(Money a, Money b) { return {a.cents + b.cents}; }
    friend constexpr Money operator-(Money a, Money b) { return {a.cents - b.cents}; }
    // A unit price times a quantity. The int is widened to 64 bits first.
    friend constexpr Money operator*(Money a, int times) { return {a.cents * times}; }
};

// dollars(12) is 12.00, that is Money{1200}.
[[nodiscard]] constexpr Money dollars(std::int64_t whole) { return {whole * 100}; }

// percent of amount, rounded to the nearest cent, a half cent up. The
// one place in the shop where money is rounded. Throws
// std::invalid_argument for a negative amount or a percent outside 0..100.
// How: amount * percent is the answer in hundredths of a cent; adding 50
// before the whole-number division by 100 rounds it instead of cutting it
// off. 10% of 50.45 is 5045 * 10 = 50450, + 50 = 50500, / 100 = 505: 5.05.
[[nodiscard]] constexpr Money percent_of(Money amount, int percent) {
    if (amount.cents < 0 || percent < 0 || percent > 100) throw std::invalid_argument("percent_of: out of range");
    return {(amount.cents * percent + 50) / 100};
}

// "50.40", or "-4.50". Works on the size of the amount and puts the sign
// in front, because % and / of a negative number give negative parts.
[[nodiscard]] inline std::string to_string(Money money) {
    const std::int64_t magnitude = money.cents < 0 ? -money.cents : money.cents;
    std::string cents = std::to_string(magnitude % 100);  // the last two digits
    if (cents.size() < 2) cents.insert(0, "0");           // 5 cents is ".05", not ".5"
    return (money.cents < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." + cents;
}
// [/snippet:money]

}  // namespace shop
