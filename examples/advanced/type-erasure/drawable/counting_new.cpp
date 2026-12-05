#include "counting_new.hpp"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <new>

// The same counter as the performance page's example, without the
// failure injection: it replaces the plain and aligned forms of the
// global operator new, and the array and nothrow forms call these.
namespace {
std::atomic<std::size_t> calls{0};
}  // namespace

std::size_t heap::allocations() noexcept { return calls.load(std::memory_order_relaxed); }

void* operator new(std::size_t size) {
    calls.fetch_add(1, std::memory_order_relaxed);
    if (void* memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc();
}

void* operator new(std::size_t size, std::align_val_t alignment) {
    calls.fetch_add(1, std::memory_order_relaxed);
    const auto align = static_cast<std::size_t>(alignment);
    if (size > SIZE_MAX - align) throw std::bad_alloc();
    const std::size_t rounded = (size + align - 1) / align * align;  // C11's aligned_alloc required this
    if (void* memory = std::aligned_alloc(align, rounded == 0 ? align : rounded)) return memory;
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
void operator delete(void* memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }
