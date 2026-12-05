// MOD-02 example: Money, a value object.
//
// Ownership: a small value; copy it freely. Thread safety: immutable, so
// safe to share between threads.
#pragma once

#include <compare>
#include <cstdint>
#include <string>

namespace lld::kinds {

// [snippet:money]
// A value object: an amount of money in cents, in the library's one
// currency. It has no identity: two Money values with the same amount are
// interchangeable. It is immutable: operations return a new value.
class Money {
public:
    // The only way to make a Money: Money::cents(150) is $1.50. A named
    // `static` function, so the unit is written at every call. constexpr
    // lets it run at compile time, which the tests use in static_assert.
    [[nodiscard]] static constexpr Money cents(std::int64_t amount) noexcept {
        return Money(amount);
    }

    [[nodiscard]] constexpr std::int64_t in_cents() const noexcept { return cents_; }

    // Arithmetic returns a new Money and leaves both inputs unchanged
    // (`const`). `other` is passed by value: a Money is one integer, as
    // cheap to copy as an int. Nothing checks for overflow; amounts in this
    // example stay far below the 64-bit limit.
    [[nodiscard]] constexpr Money operator+(Money other) const noexcept {
        return Money(cents_ + other.cents_);
    }
    [[nodiscard]] constexpr Money operator-(Money other) const noexcept {
        return Money(cents_ - other.cents_);
    }
    // `count` copies of this amount, as in "25 cents a day, times 4 days".
    [[nodiscard]] constexpr Money times(int count) const noexcept { return Money(cents_ * count); }

    // Equal amounts are equal Money; amounts are ordered.
    // `= default` asks the compiler to write the comparison by comparing
    // cents_. A defaulted <=> also gives ==, so Money gets ==, !=, <, <=, >,
    // and >=. `friend` lets this free function be declared inside the class.
    friend constexpr auto operator<=>(Money, Money) noexcept = default;

    [[nodiscard]] std::string text() const;  // for example "$1.25" or "-$0.50"

private:
    // Private, so code outside the class must write Money::cents(...) and
    // cannot pass a bare number that might mean days or dollars.
    constexpr explicit Money(std::int64_t amount) noexcept : cents_(amount) {}
    // The only data member, and no function changes it after construction.
    // (Assigning a whole new Money to a variable is still allowed.)
    std::int64_t cents_;
};
// [/snippet:money]

}  // namespace lld::kinds
