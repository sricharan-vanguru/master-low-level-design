#pragma once

// Inputs for the property tests of split(): how to make random ones,
// how to make a failing one simpler, and how to print one.

#include "property.hpp"
#include "split.hpp"

#include <cstddef>
#include <numeric>
#include <ostream>
#include <random>
#include <utility>
#include <vector>

namespace money::testing {

struct SplitInput {
    Cents total = 0;
    std::vector<int> weights;
};

inline std::ostream& operator<<(std::ostream& out, const SplitInput& in) {
    out << "total " << in.total << ", weights {";
    for (std::size_t i = 0; i < in.weights.size(); ++i) {
        out << (i == 0 ? "" : ", ") << in.weights[i];
    }
    return out << '}';
}

// [snippet:generate]
// Small numbers on purpose: ties, zeros, and totals smaller than the
// number of people are where rounding goes wrong, and with weights up
// to a million they would almost never be generated. Half the totals
// are tiny for the same reason.
// Takes the random engine by reference (std::mt19937&) so each call moves it
// on: the next call gets new numbers, and the same seed always gives the
// same sequence of inputs. prop::pick(rng, low, high) returns a number from
// low to high, both included.
inline SplitInput generate(std::mt19937& rng) {
    SplitInput in;
    // A coin toss (0 or 1) chooses the size: 0 to 20 cents, or 0 to 1,000,000.
    // The ?: picks the first choice when the toss is 0. The toss is drawn
    // first, and only the chosen branch draws another number.
    in.total = prop::pick(rng, 0, 1) == 0 ? prop::pick(rng, 0, 20) : prop::pick(rng, 0, 1'000'000);
    // pick returns a std::int64_t, so the results are cast to the types
    // used here: a std::size_t count and int weights. 1 to 8 people, each
    // with a weight from 0 to 5.
    const auto people = static_cast<std::size_t>(prop::pick(rng, 1, 8));
    for (std::size_t i = 0; i < people; ++i) {
        in.weights.push_back(static_cast<int>(prop::pick(rng, 0, 5)));
    }
    // All zeros is an input split refuses, not one it splits, so it is
    // repaired here: the first weight becomes 1. Every input is valid.
    if (std::accumulate(in.weights.begin(), in.weights.end(), 0) == 0) in.weights[0] = 1;
    return in;
}
// [/snippet:generate]

// [snippet:shrink]
// Simpler versions of a failing input, biggest steps first: a smaller
// total, one person fewer, or a smaller weight. Every candidate is still a
// valid input (at least one weight, not all zero).
// Takes the failing input read-only and returns a list of candidates; it
// does not test them. prop::check tries them in this order and keeps the
// first that still fails. Every candidate is strictly smaller in one way,
// so repeated shrinking must end.
inline std::vector<SplitInput> shrink(const SplitInput& in) {
    std::vector<SplitInput> out;
    // total - total, total - total/2, total - total/4, ..., total - 1:
    // big jumps towards zero first, then smaller ones. `step /= 2` halves
    // the step with integer division, and the loop ends when it reaches 0.
    // For a total of 6 the candidates' totals are 0, 3, 5. Each brace pair
    // {total, weights} builds a SplitInput with a copy of the weights.
    for (Cents step = in.total; step > 0; step /= 2) {
        out.push_back({in.total - step, in.weights});
    }
    // One person fewer, each way: drop weight 0, then weight 1, and so on.
    // The size() > 1 test skips this when there is only one weight, since
    // a split needs at least one.
    for (std::size_t i = 0; in.weights.size() > 1 && i < in.weights.size(); ++i) {
        // A full copy of the input; erasing from the copy leaves `in` as is.
        // begin() + i is an iterator to element i; the cast to ptrdiff_t
        // (the signed type used for iterator steps) avoids a sign-conversion warning.
        SplitInput fewer = in;
        fewer.weights.erase(fewer.weights.begin() + static_cast<std::ptrdiff_t>(i));
        // std::move hands the copy's vector over to `out` instead of copying
        // it again; `fewer` is not used afterwards.
        out.push_back(std::move(fewer));
    }
    // One weight lowered by 1, each way. A zero weight cannot go lower.
    for (std::size_t i = 0; i < in.weights.size(); ++i) {
        if (in.weights[i] == 0) continue;
        SplitInput lighter = in;
        --lighter.weights[i];
        out.push_back(std::move(lighter));
    }
    // Dropping or lowering a weight can leave only zeros, which split
    // refuses. std::erase_if (C++20) removes every candidate the lambda
    // says yes to, so the list holds valid inputs only.
    std::erase_if(out, [](const SplitInput& c) {
        return std::accumulate(c.weights.begin(), c.weights.end(), 0) == 0;
    });
    return out;
}
// [/snippet:shrink]

}  // namespace money::testing
