#pragma once

// A very small property checker: generate many inputs from a fixed
// seed, check a property on each, and when one fails, shrink it to a
// simpler input that still fails. Libraries do much more; this is
// enough to show the idea, with nothing hidden.

#include <lld_test.hpp>

#include <cstdint>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace prop {

// [snippet:pick]
// A number in [low, high], for low <= high, from the generator. std::mt19937's output is
// fixed by the standard for a given seed, but the distributions, such
// as std::uniform_int_distribution, may differ between standard
// libraries. Mapping the raw output ourselves keeps a seed's inputs the
// same everywhere. The two calls are separate statements because the
// order of two calls in one expression is unspecified. The modulo is
// slightly uneven, which does not matter for tests.
//
// How: std::mt19937 gives 32 random bits per call. Two calls are joined
// into one 64-bit number (`first << 32` moves the first 32 bits to the top
// half, and `|` puts the second in the bottom half). `raw % range` is then
// a number from 0 to range - 1, and adding `low` shifts it into
// [low, high]. Example: pick(rng, 0, 5) has range 6, so raw % 6 is 0 to 5.
// Unsigned, so all 64 random bits fit, % is never negative, and overflow wraps.
inline std::int64_t pick(std::mt19937& rng, std::int64_t low, std::int64_t high) {
    // How many values there are to choose from: high - low + 1.
    const auto range = static_cast<std::uint64_t>(high - low) + 1;
    const std::uint64_t first = rng();
    const std::uint64_t second = rng();
    // Each output fits in 32 bits, so shifting one left by 32 cannot lose any.
    const std::uint64_t raw = (first << 32) | second;
    return low + static_cast<std::int64_t>(raw % range);
}
// [/snippet:pick]

// [snippet:check]
// Checks `holds` on `runs` inputs made by `generate(rng)`. On the first
// failure, repeatedly replaces the input with the first of
// `shrink(input)` that still fails, until none does, then reports that
// input with the seed and run number, so the failure can be repeated.
// `shrink` must return only valid inputs, each simpler than its
// argument, so that shrinking ends.
//
// It is a template so that it works for any input type: Generate, Shrink,
// and Holds are whatever the caller passes (here, plain functions and a
// lambda), and the compiler checks that the calls below make sense for
// them. The input type is whatever `generate` returns; it needs an
// operator<< so the report can print it.
template <class Generate, class Shrink, class Holds>
void check(const std::string& name, std::uint32_t seed, int runs, Generate generate,
           Shrink shrink, Holds holds) {
    // One engine for the whole check, started from the seed: run 0 always
    // gets the same input, run 1 the next one, and so on.
    std::mt19937 rng(seed);
    for (int run = 0; run < runs; ++run) {
        auto input = generate(rng);
        if (holds(input)) continue;  // the property is true here: next input

        // A failure. Keep a copy of the input as generated, for the report,
        // then shrink `input` itself.
        const auto original = input;
        // Repeat until a whole pass finds no simpler failing candidate.
        // `simpler` starts true so the loop runs at least once; each pass
        // sets it false and only a candidate that still fails sets it true.
        for (bool simpler = true; simpler;) {
            simpler = false;
            // shrink(input) returns a new vector that lives until this
            // range-for ends, so `candidate` may refer into it safely.
            for (auto& candidate : shrink(input)) {
                if (!holds(candidate)) {
                    // Still fails, and is simpler: it becomes the input.
                    // Moving is safe because the candidate list is not used
                    // again; `break` leaves it, and the next pass asks shrink
                    // for candidates of the new input. This is greedy: the
                    // first failing candidate wins, and it never looks back.
                    input = std::move(candidate);
                    simpler = true;
                    break;
                }
            }
        }
        // Build the message in a string stream, using the input's
        // operator<<, and report it once. The seed and run number let anyone
        // repeat the failure. \" is a double quote inside the string.
        std::ostringstream message;
        message << "property \"" << name << "\" failed (seed " << seed << ", run " << run
                << ")\n    generated: " << original << "\n    shrunk to: " << input;
        ::lld::test::report_failure(__FILE__, __LINE__, message.str());
        return;  // report the first failure only; the rest would be noise
    }
}
// [/snippet:check]

}  // namespace prop
