#include "counting_new.hpp"
#include "layouts.hpp"
#include "particle.hpp"
#include "query.hpp"

#include <lld_test.hpp>

#include <array>
#include <cstddef>
#include <memory_resource>
#include <new>
#include <vector>

using namespace particles;

namespace {

constexpr float frame = 1.0f / 64;

template <typename Layout>
void add_samples(Layout& layout, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) layout.add(sample_particle(i));
}

template <typename Layout>
std::vector<Particle> contents(const Layout& layout) {
    std::vector<Particle> all;
    for (std::size_t i = 0; i < layout.size(); ++i) all.push_back(layout.particle(i));
    return all;
}

}  // namespace

// [snippet:allocation-tests]
// Each test counts with heap::AllocationCounter, which measures from the
// line that creates it. add_samples(layout, n), a helper earlier in this
// file, adds sample particles 0 to n - 1.

// Proves the cost of filling each layout after one reserve: one vector
// allocates once, eight columns allocate eight times, and one allocation
// per particle adds one for each particle. The counter is never reset,
// so each check adds to the expected total of the one before.
LLD_TEST(after_one_reserve_adding_allocates_once_per_vector) {
    ArrayOfStructs aos;
    StructOfArrays soa;
    PointerPerParticle pointers;
    const heap::AllocationCounter counter;
    aos.reserve(500);
    add_samples(aos, 500);
    LLD_CHECK_EQ(counter.count(), std::size_t{1});
    soa.reserve(500);
    add_samples(soa, 500);
    LLD_CHECK_EQ(counter.count(), std::size_t{1 + 8});  // one per column
    pointers.reserve(500);
    add_samples(pointers, 500);
    // The pointer vector itself, then one make_unique per particle.
    LLD_CHECK_EQ(counter.count(), std::size_t{1 + 8 + 1 + 500});
}

// The exact count depends on the standard library's growth factor, so
// this checks only that growth happens a few times, not once per add.
LLD_TEST(without_reserve_the_vector_grows_a_few_times) {
    ArrayOfStructs aos;
    const heap::AllocationCounter counter;
    add_samples(aos, 1000);
    LLD_CHECK(counter.count() > 1);
    LLD_CHECK(counter.count() < 50);
}

// Proves that 64 frames of update, including removing the dead, allocate
// nothing in any layout: moving numbers and shrinking vectors never asks
// for memory. The counter starts after the particles were added.
LLD_TEST(frames_allocate_nothing) {
    ArrayOfStructs aos;
    StructOfArrays soa;
    PointerPerParticle pointers;
    add_samples(aos, 1000);
    add_samples(soa, 1000);
    add_samples(pointers, 1000);
    const heap::AllocationCounter counter;
    for (int f = 0; f < 64; ++f) {
        aos.update(frame);
        soa.update(frame);
        pointers.update(frame);
    }
    LLD_CHECK_EQ(counter.count(), std::size_t{0});
}

// Removing particles keeps a vector's capacity, so refilling the same
// number reuses it. Only the layout with one allocation per particle
// pays again for every new particle.
LLD_TEST(refilling_after_deaths_reuses_capacity) {
    ArrayOfStructs aos;
    StructOfArrays soa;
    PointerPerParticle pointers;
    add_samples(aos, 1000);
    add_samples(soa, 1000);
    add_samples(pointers, 1000);
    for (int f = 0; f < 64; ++f) {
        aos.update(frame);
        soa.update(frame);
        pointers.update(frame);
    }
    const std::size_t refill = 1000 - aos.size();
    LLD_CHECK(refill > 0);  // some did die, or the test would prove nothing

    const heap::AllocationCounter counter;
    add_samples(aos, refill);
    add_samples(soa, refill);
    LLD_CHECK_EQ(counter.count(), std::size_t{0});
    // The pointer vector also has room, but each new particle is a new
    // heap object: exactly one allocation each.
    add_samples(pointers, refill);
    LLD_CHECK_EQ(counter.count(), refill);
}
// [/snippet:allocation-tests]

// [snippet:soa-failure-test]
// A full StructOfArrays must grow all eight columns to add one more
// particle. Make each of those eight allocations fail in turn: every
// time, the particles must be unchanged and the columns still in step,
// so the next add works.
//
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. heap::fail_after(n) lets n more allocations
// succeed and makes the one after fail with std::bad_alloc, so fail_at 0
// fails the first column's reserve and fail_at 7 the last one's.
LLD_TEST(a_failed_add_leaves_the_columns_in_step) {
    for (int fail_at = 0; fail_at < 8; ++fail_at) {
        // A fresh, full object each time round: 4 particles in columns
        // that can hold exactly 4, so the fifth add must allocate.
        StructOfArrays soa;
        soa.reserve(4);  // GCC's library gives exactly 4; elsewhere this test fails loudly
        add_samples(soa, 4);
        const std::vector<Particle> before = contents(soa);

        heap::fail_after(fail_at);
        LLD_CHECK_THROWS(soa.add(sample_particle(4)), std::bad_alloc);
        // A failure resets itself, but if no allocation failed (which the
        // check above reports), this stops it from hitting a later one.
        heap::stop_failing();

        // The failed add changed nothing that can be seen, and the object
        // still works: the same add now succeeds.
        LLD_CHECK_EQ(soa.size(), std::size_t{4});
        LLD_CHECK(contents(soa) == before);
        soa.add(sample_particle(4));
        LLD_CHECK_EQ(soa.size(), std::size_t{5});
        LLD_CHECK(soa.particle(4) == sample_particle(4));
    }
}
// [/snippet:soa-failure-test]

// [snippet:arena-tests]
// Proves that a query whose result fits in a 4 KiB stack buffer makes no
// heap allocation at all: the pmr vector's memory all comes from the
// arena. 15 indexes, even with the vector's growth along the way, need
// far less than 4096 bytes.
LLD_TEST(a_query_that_fits_in_the_arena_allocates_nothing) {
    ArrayOfStructs aos;
    add_samples(aos, 1000);
    std::array<std::byte, 4096> buffer;
    std::pmr::monotonic_buffer_resource arena(buffer.data(), buffer.size());
    const heap::AllocationCounter counter;
    const std::pmr::vector<std::size_t> found = inside(aos, Box{0, 0, 4, 2}, &arena);
    LLD_CHECK_EQ(counter.count(), std::size_t{0});
    LLD_CHECK_EQ(found.size(), std::size_t{15});  // x 0 to 4, y 0 to 2
}

// When the buffer runs out, the arena asks its upstream resource, which
// by default is the global operator new. The query still works.
LLD_TEST(a_query_too_big_for_the_arena_falls_back_to_the_heap) {
    ArrayOfStructs aos;
    add_samples(aos, 1000);
    std::array<std::byte, 64> buffer;  // room for at most 8 indexes of 8 bytes (64-bit)
    std::pmr::monotonic_buffer_resource arena(buffer.data(), buffer.size());
    const heap::AllocationCounter counter;
    const std::pmr::vector<std::size_t> found = inside(aos, Box{0, 0, 39, 24}, &arena);
    LLD_CHECK(counter.count() > 0);
    LLD_CHECK_EQ(found.size(), std::size_t{1000});
}
// [/snippet:arena-tests]
