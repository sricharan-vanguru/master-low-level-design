// CPP-08 tests: copies are independent, moves transfer and empty the source,
// and moves are noexcept so std::vector moves elements when it grows.
#include "buffer.hpp"

#include <lld_test.hpp>

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using lld::copymove::Buffer;
using lld::copymove::counts;

// [snippet:tests]
// LLD_TEST(name) defines one test; LLD_CHECK(condition) fails it if the
// condition is false; LLD_CHECK_EQ(actual, expected) fails it if the two
// values differ, and prints both. Each test first sets trace to false so
// the copies and moves are counted but not printed.

// Changing the copy must leave the original alone: each owns its bytes.
LLD_TEST(a_copy_is_independent) {
    lld::copymove::trace = false;
    Buffer original("a", 4);
    Buffer copy = original;
    copy.set(0, 'x');
    LLD_CHECK_EQ(original.get(0), '\0');  // new bytes start as zero
    LLD_CHECK_EQ(copy.get(0), 'x');
    LLD_CHECK_EQ(original.size(), copy.size());
}

// After a move, the target has the bytes and name, the source is in its
// documented empty state, and the source can still be given a new value.
LLD_TEST(a_move_transfers_and_leaves_the_source_empty) {
    lld::copymove::trace = false;
    Buffer source("a", 4);
    source.set(1, 'y');
    Buffer target = std::move(source);
    LLD_CHECK_EQ(target.get(1), 'y');
    LLD_CHECK_EQ(target.name(), std::string("a"));
    // std::size_t{0} makes the expected value the same type as size().
    LLD_CHECK_EQ(source.size(), std::size_t{0});  // the documented moved-from state
    LLD_CHECK(source.name().empty());
    source = Buffer("reused", 2);  // a moved-from object can be given a new value
    LLD_CHECK_EQ(source.size(), std::size_t{2});
}

// std::move on a const object picks the copy constructor: one copy, no
// moves, and the const source keeps its 4 bytes.
LLD_TEST(std_move_on_a_const_object_copies) {
    lld::copymove::trace = false;
    counts = {};
    const Buffer frozen("f", 4);
    Buffer other = std::move(frozen);
    LLD_CHECK_EQ(counts.copies, 1);
    LLD_CHECK_EQ(counts.moves, 0);
    LLD_CHECK_EQ(frozen.size(), std::size_t{4});
}

// When the vector grows, it relocates the old element with the move
// constructor, not the copy constructor, because the move is noexcept.
LLD_TEST(a_growing_vector_moves_because_the_move_is_noexcept) {
    // static_assert is checked by the compiler: if Buffer's move
    // constructor were not noexcept, this file would not compile.
    static_assert(std::is_nothrow_move_constructible_v<Buffer>);
    lld::copymove::trace = false;
    std::vector<Buffer> shelf;
    shelf.reserve(1);
    // emplace_back passes ("first", 4) to Buffer's constructor and builds
    // the element in place inside the vector, so no copy or move is needed.
    shelf.emplace_back("first", 4);
    counts = {};  // count only what the next line does
    shelf.emplace_back("second", 4);  // reallocates: the first element is relocated
    LLD_CHECK_EQ(counts.copies, 0);
    LLD_CHECK_EQ(counts.moves, 1);
}
// [/snippet:tests]
