#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace atm {

// [snippet:money]
// An amount in cents. Never a double: a bank adds and subtracts exactly,
// and 0.1 + 0.2 is not 0.3 in binary floating point.
// std::int64_t is a whole number of exactly 64 bits, so even very large
// balances fit. Money{} is zero, and Money{13000} is 130.00.
struct Money {
    std::int64_t cents = 0;

    // `<=> ... = default` asks the compiler to write every comparison
    // (==, !=, <, <=, >, >=) by comparing `cents`, so amounts can be
    // compared like numbers. `friend` inside the struct makes these free
    // functions that the compiler finds whenever a Money is involved.
    friend constexpr auto operator<=>(const Money&, const Money&) = default;
    // Adding or subtracting two amounts gives a new amount. The arguments
    // are taken by value: a Money is one number, as cheap to copy as an
    // int. `{a.cents + b.cents}` builds the Money to return.
    friend constexpr Money operator+(Money a, Money b) { return {a.cents + b.cents}; }
    friend constexpr Money operator-(Money a, Money b) { return {a.cents - b.cents}; }
};

// dollars(20) is 2000 cents: a readable way to write whole amounts.
[[nodiscard]] constexpr Money dollars(std::int64_t whole) { return {whole * 100}; }

// "120.00", or "-5.50". Works on the size of the amount (its magnitude)
// and puts the minus sign back at the end, because % and / on a negative
// number give negative parts in C++ (-550 % 100 is -50).
[[nodiscard]] inline std::string to_string(Money money) {
    const std::int64_t magnitude = money.cents < 0 ? -money.cents : money.cents;
    // The cents part, 0 to 99. A single digit gets a leading zero, so
    // 5 cents prints as "05" and 12005 cents as "120.05", not "120.5".
    std::string cents = std::to_string(magnitude % 100);
    if (cents.size() < 2) cents.insert(0, "0");
    // Whole units are magnitude / 100: integer division drops the cents.
    return (money.cents < 0 ? "-" : "") + std::to_string(magnitude / 100) + "." + cents;
}
// [/snippet:money]

}  // namespace atm
