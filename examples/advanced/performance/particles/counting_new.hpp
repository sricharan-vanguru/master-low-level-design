#pragma once

#include <cstddef>

// Counts calls to the global operator new, plain and aligned, which
// counting_new.cpp replaces. Link that file only into programs that want
// counting: the replacement applies to the whole program.
namespace heap {

// [snippet:counter]
// How many times the global operator new has been called so far.
[[nodiscard]] std::size_t allocations() noexcept;

// Counts the allocations made from its construction onwards.
// It remembers the global count when it is created; count() is how much
// the global count has grown since. It counts allocations from every
// thread, and it never resets anything, so several counters can be
// alive at once, each measuring from its own start.
class AllocationCounter {
public:
    AllocationCounter() noexcept : start_(allocations()) {}
    [[nodiscard]] std::size_t count() const noexcept { return allocations() - start_; }

private:
    std::size_t start_;  // the global count at construction
};
// [/snippet:counter]

// Makes the allocation after the next n allocations throw std::bad_alloc,
// once. For tests of what a failed allocation leaves behind.
void fail_after(int n) noexcept;
void stop_failing() noexcept;

}  // namespace heap
