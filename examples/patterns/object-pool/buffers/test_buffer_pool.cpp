#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "buffer_pool.hpp"
#include "lld_test.hpp"

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for ==, and prints both values when they differ; LLD_CHECK_THROWS(expr,
// type) fails unless the expression throws that type of exception. They
// come from the site's small test header, lld_test.hpp.

// Lending and refusing: two buffers can be lent, a third request gets an
// empty optional, and ending a lease makes its buffer available again.
LLD_TEST(a_pool_lends_each_buffer_once_and_refuses_when_empty) {
    BufferPool pool{2, 8};
    LLD_CHECK_EQ(pool.available(), std::size_t{2});
    LLD_CHECK_EQ(pool.buffer_size(), std::size_t{8});
    std::optional<BufferPool::Lease> a = pool.try_acquire();
    std::optional<BufferPool::Lease> b = pool.try_acquire();
    LLD_CHECK(a && b);  // both optionals hold a lease
    LLD_CHECK(a->bytes().data() != b->bytes().data());  // two different buffers
    LLD_CHECK_EQ(a->bytes().size(), std::size_t{8});
    LLD_CHECK(!pool.try_acquire());  // none left: an empty optional
    // reset() destroys the Lease inside the optional, so its destructor runs.
    a.reset();  // the lease ends, and the buffer goes back
    LLD_CHECK_EQ(pool.available(), std::size_t{1});
    // The returned optional is a temporary, destroyed at the end of this
    // statement, so the lease it holds gives the buffer straight back.
    LLD_CHECK(pool.try_acquire().has_value());  // a temporary lease: back at once
    LLD_CHECK_EQ(pool.available(), std::size_t{1});

    // A pool of no buffers, or of zero-byte buffers, is refused.
    LLD_CHECK_THROWS(BufferPool(0, 8), std::invalid_argument);
    LLD_CHECK_THROWS(BufferPool(2, 0), std::invalid_argument);
}

// One buffer of 4 bytes: fill it, end the lease, and lease it again. The
// second lease must get the same memory, now all zero bytes.
LLD_TEST(a_returned_buffer_is_wiped_and_reused) {
    BufferPool pool{1, 4};
    const char* address = nullptr;
    {  // the lease ends at the closing brace
        const std::optional<BufferPool::Lease> lease = pool.try_acquire();
        write_message(lease->bytes(), "abcd");
        address = lease->bytes().data();
    }
    const std::optional<BufferPool::Lease> again = pool.try_acquire();
    LLD_CHECK(again->bytes().data() == address);  // the same buffer, reused
    // std::all_of asks the lambda about every byte; true only if all are zero.
    LLD_CHECK(std::all_of(again->bytes().begin(), again->bytes().end(), [](char c) { return c == '\0'; }));
    // Five characters do not fit in four bytes, so write_message refuses.
    LLD_CHECK_THROWS(write_message(again->bytes(), "abcde"), std::length_error);
}

// Moving a lease hands over the one buffer it holds; at no point do two
// leases hold the same buffer, and no buffer is lost or given back twice.
LLD_TEST(moving_a_lease_moves_the_one_owner) {
    BufferPool pool{2, 4};
    std::optional<BufferPool::Lease> first = pool.try_acquire();
    // *first is the Lease inside the optional. std::move lets the move
    // constructor take its buffer. The optional still holds a Lease
    // object, but that lease is now empty.
    BufferPool::Lease moved = std::move(*first);
    LLD_CHECK(first->bytes().empty());  // moved from: holds nothing
    first.reset();                      // and gives nothing back
    LLD_CHECK_EQ(pool.available(), std::size_t{1});  // moved still holds one

    std::optional<BufferPool::Lease> second = pool.try_acquire();
    LLD_CHECK_EQ(pool.available(), std::size_t{0});
    moved = std::move(*second);  // moved gives back its own buffer first
    LLD_CHECK_EQ(pool.available(), std::size_t{1});

    std::vector<BufferPool::Lease> kept;  // move-only leases can live in containers
    kept.push_back(std::move(moved));  // the vector's lease now holds the buffer
    kept.clear();    // destroys that lease: its buffer goes back
    second.reset();  // second was moved from, so it gives nothing back
    LLD_CHECK_EQ(pool.available(), std::size_t{2});  // both back, each exactly once
}
// [/snippet:tests]
