#pragma once

#include <ranges>

// [snippet:stats]
// Works on any forward range of numbers: a std::vector, a RingBuffer, ...
// Returns the mean of the values, or 0.0 for an empty range.
//
// `template <std::ranges::forward_range Range>` makes one function for
// every argument type, with a rule: the type must be a forward range
// (it has begin() and end(), and its iterators are forward iterators).
// Pass anything else and the compiler refuses, naming that rule.
template <std::ranges::forward_range Range>
double average(const Range& values) {
    double sum = 0.0;
    std::size_t count = 0;  // counted here, so the range need not have size()
    // Range-for calls values.begin() and values.end() and steps with ++,
    // so for a RingBuffer the values arrive oldest first.
    for (const auto& value : values) {
        sum += value;
        ++count;
    }
    // An empty range would divide by 0, so it is given 0.0 instead.
    // static_cast<double> turns the count into a double for the division.
    return count == 0 ? 0.0 : sum / static_cast<double>(count);
}
// [/snippet:stats]
