#include "property.hpp"
#include "split.hpp"
#include "split_input.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

using money::Cents;
using money::split;
using money::testing::generate;
using money::testing::shrink;
using money::testing::SplitInput;

namespace {
constexpr std::uint32_t seed = 20261119;
constexpr int runs = 2000;

Cents weight_sum(const SplitInput& in) {
    return std::accumulate(in.weights.begin(), in.weights.end(), Cents{0});
}
}  // namespace

// [snippet:properties]
// How each property test reads: prop::check(name, seed, runs, generate,
// shrink, holds) makes `runs` (2000) random inputs with `generate`, starting
// from the fixed `seed`, and calls `holds` on each. `holds` is the lambda at
// the end: it gets one SplitInput (a total and a list of weights) and
// returns true if the property is true for it. On the first false, the
// checker uses `shrink` to find a simpler failing input and reports it.
// The lambdas capture nothing ([]): everything they need is the input.

// S1: one part per weight, and the parts add up to the total exactly.
LLD_TEST(the_parts_add_up_to_the_total) {
    prop::check("parts add up", seed, runs, generate, shrink, [](const SplitInput& in) {
        const std::vector<Cents> parts = split(in.total, in.weights);
        // std::accumulate adds up a range, starting from its last argument.
        // Cents{0} makes the running sum a 64-bit Cents; a plain 0 would make
        // it an int, which is too small for large totals.
        return parts.size() == in.weights.size() &&
               std::accumulate(parts.begin(), parts.end(), Cents{0}) == in.total;
    });
}

// S2: each part is its exact share rounded down, or that plus one cent; a
// share that is already whole cents must not be changed at all.
LLD_TEST(each_part_is_its_exact_share_rounded_down_or_one_cent_more) {
    prop::check("within a cent", seed, runs, generate, shrink, [](const SplitInput& in) {
        const std::vector<Cents> parts = split(in.total, in.weights);
        // "Assume true, look for a false": any bad part returns false at
        // once; if the loop finishes, every part was fine.
        for (std::size_t i = 0; i < parts.size(); ++i) {
            const Cents exact_times_sum = in.total * in.weights[i];
            const Cents down = exact_times_sum / weight_sum(in);
            const bool exact = exact_times_sum % weight_sum(in) == 0;
            // Allowed: exactly `down`, or `down + 1` when the share was not
            // whole. So it fails if the part is not `down` and either the
            // share was whole (no rounding allowed) or the part is not
            // `down + 1` either.
            if (parts[i] != down && (exact || parts[i] != down + 1)) return false;
        }
        return true;
    });
}

// Monotonic: no rule says it directly, but it follows from S2 and S3. If
// person `i` has a larger weight than person `j`, `i` must not pay less.
LLD_TEST(a_larger_weight_never_gets_a_smaller_part) {
    prop::check("monotonic", seed, runs, generate, shrink, [](const SplitInput& in) {
        const std::vector<Cents> parts = split(in.total, in.weights);
        // Compare every pair `(i, j)`, both ways round. With at most 8 people
        // that is at most 64 comparisons per input.
        for (std::size_t i = 0; i < parts.size(); ++i) {
            for (std::size_t j = 0; j < parts.size(); ++j) {
                if (in.weights[i] > in.weights[j] && parts[i] < parts[j]) return false;
            }
        }
        return true;
    });
}
// [/snippet:properties]

// [snippet:metamorphic]
// A metamorphic property relates two calls instead of checking one
// answer: doubling every weight describes the same proportions, so it
// must give exactly the same parts. No test needs to know what the
// parts should be.
LLD_TEST(scaling_every_weight_changes_nothing) {
    prop::check("scale invariant", seed, runs, generate, shrink, [](const SplitInput& in) {
        // A copy of the weights, each doubled in place: `int& w` is a
        // reference to the element in `doubled`, so `w *= 2` changes it.
        // in.weights itself is const and untouched. The generator keeps
        // weights at most 5, so doubled ones stay far below max_weight.
        std::vector<int> doubled = in.weights;
        for (int& w : doubled) w *= 2;
        // Same total, same proportions: the two answers must be equal.
        return split(in.total, in.weights) == split(in.total, doubled);
    });
}
// [/snippet:metamorphic]
