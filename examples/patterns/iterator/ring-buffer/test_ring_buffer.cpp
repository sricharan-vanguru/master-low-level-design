#include <algorithm>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "lld_test.hpp"
#include "ring_buffer.hpp"
#include "stats.hpp"

namespace {
// Copies the buffer's values, in iteration order, into a std::vector, so
// a test can compare the whole sequence with one ==. The vector
// constructor that takes two iterators copies everything from the first
// up to (not including) the second.
template <typename T>
std::vector<T> to_vector(const RingBuffer<T>& buffer) {
    return std::vector<T>(buffer.begin(), buffer.end());
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and also prints both values when they differ.
// They come from the site's small test header, lld_test.hpp.
//
// Room for 3, four pushes: 4 overwrites 1 in slot 0, and oldest() moves
// to slot 1. The test pins down the layout a caller is forced to know.
LLD_TEST(before_storage_order_is_not_the_reading_order_after_a_wrap) {
    before::Readings readings{3};
    for (double t : {1.0, 2.0, 3.0, 4.0}) {
        readings.push(t);
    }
    // The caller must know that 2 is the oldest and that 4 sits before it.
    // The extra brackets round the vector are needed because the macro
    // would otherwise split its argument at the commas inside the braces.
    LLD_CHECK(readings.storage() == (std::vector<double>{4.0, 2.0, 3.0}));
    LLD_CHECK_EQ(readings.oldest(), std::size_t{1});
}
// [/snippet:before-tests]

// [snippet:tests]
// static_assert is checked by the compiler: if the condition is false,
// the file does not compile. These two ask the C++20 concepts whether the
// iterator is a forward iterator and the buffer a forward range.
static_assert(std::forward_iterator<RingBuffer<int>::const_iterator>);
static_assert(std::ranges::forward_range<const RingBuffer<int>>);

// Before the wrap: two values, in push order. After five pushes into room
// for 3, the 1 and 2 are gone and 3, 4, 5 come out oldest first, even
// though 4 and 5 now sit in slots 0 and 1. to_vector is the small helper
// at the top of the test file: it copies the values out in visiting order.
LLD_TEST(iteration_goes_from_oldest_to_newest_before_and_after_a_wrap) {
    RingBuffer<int> buffer{3};
    buffer.push(1);
    buffer.push(2);
    LLD_CHECK(to_vector(buffer) == (std::vector<int>{1, 2}));
    buffer.push(3);
    buffer.push(4);
    buffer.push(5);
    LLD_CHECK(to_vector(buffer) == (std::vector<int>{3, 4, 5}));
    LLD_CHECK_EQ(buffer.size(), std::size_t{3});
}

// With nothing pushed, begin() and end() are both position 0, so they
// are equal and a loop runs no times. std::ranges::distance counts the
// steps from begin() to end().
LLD_TEST(an_empty_buffer_has_nothing_to_visit) {
    const RingBuffer<int> buffer{2};
    LLD_CHECK(buffer.begin() == buffer.end());
    LLD_CHECK_EQ(std::ranges::distance(buffer), std::ptrdiff_t{0});
}

// After the wrap the buffer holds 40, 20, 30 (10 was overwritten). The
// algorithms see exactly those: the highest is 40, the average is
// (40 + 20 + 30) / 3 = 30, and find returns end() ("not found") for 10.
LLD_TEST(standard_algorithms_and_generic_code_work_on_the_buffer) {
    RingBuffer<double> buffer{3};
    for (double t : {10.0, 40.0, 20.0, 30.0}) {
        buffer.push(t);
    }
    LLD_CHECK_EQ(*std::ranges::max_element(buffer), 40.0);
    LLD_CHECK_EQ(average(buffer), 30.0);
    LLD_CHECK(std::ranges::find(buffer, 10.0) == buffer.end());
}

// Strings, so that it->size() means something: "a" has size 1.
// `auto before = it++;` keeps the old position ("a") while `it` moves on
// to "bc"; one more ++ reaches end(). Two default-made iterators (no
// buffer, position 0) compare equal, as forward iterators must.
LLD_TEST(iterators_follow_the_standard_conventions) {
    RingBuffer<std::string> buffer{2};
    buffer.push("a");
    buffer.push("bc");
    auto it = buffer.begin();
    LLD_CHECK_EQ(it->size(), std::size_t{1});
    auto before = it++;
    LLD_CHECK_EQ(*before, std::string{"a"});
    LLD_CHECK_EQ(*it, std::string{"bc"});
    LLD_CHECK(++it == buffer.end());
    LLD_CHECK(RingBuffer<std::string>::const_iterator{} == RingBuffer<std::string>::const_iterator{});
}

// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// an exception of that type. A capacity of 0 must be refused.
LLD_TEST(a_buffer_needs_room_for_one_value) {
    LLD_CHECK_THROWS(RingBuffer<int>{0}, std::invalid_argument);
}
// [/snippet:tests]
