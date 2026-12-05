#pragma once

// Splitting an amount of money into parts, such as a shared bill. Money
// is whole cents, so a split rarely comes out even; the rounding rule
// below decides who gets the cents left over.

#include <cstdint>
#include <vector>

namespace money {

using Cents = std::int64_t;

// [snippet:api]
// Cents is std::int64_t, a 64-bit whole number (defined above): money is
// counted in whole cents so that no fractions of a cent, and no floating-
// point rounding, ever appear.
//
// The two limits. Large enough for any bill, small enough that total * weight
// cannot overflow a 64-bit integer: 10^12 * 10^6 is 10^18, below the
// largest int64_t, about 9.2 * 10^18. `inline constexpr` makes each a
// compile-time constant that can live in a header included by many files.
// The ' marks in 1'000'000 are digit separators, only there for reading.
inline constexpr Cents max_total = 1'000'000'000'000;  // ten billion in whole units
inline constexpr int max_weight = 1'000'000;

// Splits `total` into one part per weight, in proportion to the weights.
// The parts always add up to `total`. Each part is its exact share
// rounded down or up; a share of whole cents is not rounded. The cents
// left over after rounding down go, one each, to the parts whose exact
// shares were rounded down the most, and among equal ones, to the
// earliest. Example: split(100, {1, 2}) is {33, 67}; the exact shares are
// 33.33... and 66.66..., and the one cent left over goes to the second
// part, whose share lost more (0.66...) when rounded down.
// Throws std::invalid_argument if there are no weights, a
// weight or the total is negative, or every weight is zero;
// std::out_of_range if total > max_total or a weight > max_weight.
[[nodiscard]] std::vector<Cents> split(Cents total, const std::vector<int>& weights);

// split(total, {1, 1, ..., 1}) with `people` ones: the first people get
// the extra cents (every share loses the same amount when rounded down, so
// the tie rule gives them to the earliest): split_equally(10, 3) is
// {4, 3, 3}. Throws std::invalid_argument if people < 1.
[[nodiscard]] std::vector<Cents> split_equally(Cents total, int people);
// [/snippet:api]

}  // namespace money
