#pragma once

#include <cstddef>

// Counts calls to the global operator new, which counting_new.cpp
// replaces. Link that file only into programs that want counting: the
// replacement applies to the whole program.
namespace heap {

// How many times the global operator new has been called so far.
[[nodiscard]] std::size_t allocations() noexcept;

// Counts the allocations made from its construction onwards.
class AllocationCounter {
public:
    AllocationCounter() noexcept : start_(allocations()) {}
    [[nodiscard]] std::size_t count() const noexcept { return allocations() - start_; }

private:
    std::size_t start_;
};

}  // namespace heap
