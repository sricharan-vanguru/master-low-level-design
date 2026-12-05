// ADV-03 example: an exact amount of money in one of several currencies.
//
// Ownership: a small value; copy it freely. Thread safety: immutable, so
// safe to share between threads.
#pragma once

#include <compare>
#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace pay {

enum class Currency { eur, usd, jpy };

[[nodiscard]] std::string_view code(Currency currency) noexcept;  // "EUR"

// How many digits the minor unit has: 2 for EUR and USD (cents), 0 for JPY.
[[nodiscard]] int minor_digits(Currency currency) noexcept;

// Thrown when an operation combines amounts in two currencies.
class CurrencyMismatch : public std::invalid_argument {
public:
    CurrencyMismatch(Currency left, Currency right);
};

// [snippet:money]
// An amount held exactly, as a whole number of the currency's minor unit.
//
// Contract for every operation:
// - Combining two amounts needs one currency; otherwise it throws
//   CurrencyMismatch.
// - A result that does not fit in std::int64_t throws std::overflow_error.
// - Nothing converts to or from floating point.
class Money {
public:
    // Every std::int64_t is a valid amount, including negative ones (a
    // refund or a credit), so this has no precondition.
    // A named factory instead of a public constructor: the name says the
    // number is in minor units, so from_minor(499, Currency::eur) reads as
    // "499 cents", EUR 4.99. `static` means it is called on the class,
    // Money::from_minor(...), not on an existing Money.
    [[nodiscard]] static constexpr Money from_minor(std::int64_t units, Currency currency) noexcept {
        return Money(units, currency);
    }

    // Money::from_minor(4.99, Currency::eur) would otherwise compile and quietly
    // become 4 cents. Deleting the floating-point form makes it an error.
    // How: `template <std::floating_point F>` is a version of from_minor for
    // any F that is float, double, or long double. For a double argument it
    // is an exact match, so the compiler prefers it to converting the double
    // to int64_t, and `= delete` turns picking it into a compile error. For
    // an integer argument the constraint fails, so the version above is used.
    template <std::floating_point F>
    static Money from_minor(F units, Currency currency) = delete;

    [[nodiscard]] constexpr std::int64_t minor_units() const noexcept { return units_; }
    [[nodiscard]] constexpr Currency currency() const noexcept { return currency_; }

    // Equal when the currency and the amount are both equal, so EUR 0 is
    // not equal to USD 0.
    // `= default` compares the members one by one (units_, then currency_),
    // and never throws. != comes with it automatically.
    friend bool operator==(Money, Money) noexcept = default;

private:
    // Private, so code outside the class must go through from_minor.
    constexpr Money(std::int64_t units, Currency currency) noexcept
        : units_(units), currency_(currency) {}

    std::int64_t units_;
    Currency currency_;
};

// The arithmetic needs only the public interface, so it is not a friend.
// Each takes its Money by value (a Money is two small fields, cheap to
// copy) and returns a new Money. + and - throw CurrencyMismatch for two
// currencies; all four throw std::overflow_error if the result does not fit.
[[nodiscard]] Money operator+(Money left, Money right);
[[nodiscard]] Money operator-(Money left, Money right);
[[nodiscard]] Money operator*(Money amount, std::int64_t times);
[[nodiscard]] Money operator*(std::int64_t times, Money amount);

// Ordering two currencies has no answer, so this throws CurrencyMismatch.
// From this one function the compiler provides <, <=, > and >= for Money.
// std::strong_ordering is the result type of <=>: less, equal, or greater.
[[nodiscard]] std::strong_ordering operator<=>(Money left, Money right);

// Money * 1.5 would otherwise convert 1.5 to 1 without a word.
// The same trick as the deleted from_minor above, for both orders.
template <std::floating_point F>
Money operator*(Money amount, F times) = delete;
template <std::floating_point F>
Money operator*(F times, Money amount) = delete;
// [/snippet:money]

// "EUR 12.34", "EUR -0.05", "JPY 1200".
[[nodiscard]] std::string to_string(Money amount);

// [snippet:allocate]
// Splits amount into `parts` amounts that add up to exactly amount and
// differ by at most one minor unit. The parts that take an extra unit
// come first, so EUR 10.00 in 3 parts is EUR 3.34, 3.33, 3.33, and
// EUR -10.00 is EUR -3.34, -3.33, -3.33.
// Throws std::invalid_argument if parts < 1. The parts are in the same
// currency as amount, and the vector has exactly `parts` elements.
[[nodiscard]] std::vector<Money> allocate(Money amount, int parts);
// [/snippet:allocate]

}  // namespace pay
