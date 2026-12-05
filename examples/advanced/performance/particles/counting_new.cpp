#include "counting_new.hpp"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace {
std::atomic<std::size_t> calls{0};
std::atomic<int> countdown{-1};  // -1: never fail
}  // namespace

std::size_t heap::allocations() noexcept { return calls.load(std::memory_order_relaxed); }
void heap::fail_after(int n) noexcept { countdown.store(n, std::memory_order_relaxed); }
void heap::stop_failing() noexcept { countdown.store(-1, std::memory_order_relaxed); }

// [snippet:counting-new]
// Replaces the global operator new for the programs this file is linked
// into: the plain form and the aligned form, which std::pmr uses. The
// array and nothrow forms call these by default, so they are counted
// too.
//
// `calls` and `countdown`, declared at the top of this file, are atomics
// so that counting is safe from any thread. memory_order_relaxed is
// enough because they are only counts: no other data is published
// through them.
namespace {
// Called first by every operator new below. Counts the call, then, if a
// test asked for a failure, decides whether this is the call that fails.
// countdown is -1 for "never fail", 0 for "fail this call", and a larger
// number for "let that many more calls succeed first".
// The load and the store are separate steps, not one atomic update, so
// fail_after is only reliable in a program with one thread, which is how
// the tests use it.
void count_or_fail() {
    calls.fetch_add(1, std::memory_order_relaxed);  // a failed call is counted too
    const int left = countdown.load(std::memory_order_relaxed);
    if (left == 0) {
        countdown.store(-1, std::memory_order_relaxed);  // fail only once
        throw std::bad_alloc();  // what a real out-of-memory new throws
    }
    if (left > 0) countdown.store(left - 1, std::memory_order_relaxed);
}
}  // namespace

// The plain form, used by `new T`, std::make_unique, and containers with
// the default allocator. It must return usable memory or throw; it may
// never return null.
void* operator new(std::size_t size) {
    count_or_fail();
    // new of zero bytes must still return a unique pointer, but malloc(0)
    // may return null, so ask for one byte instead.
    if (void* memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc();
}

// The aligned form, used for types that need more alignment than malloc
// guarantees, and by std::pmr's default resource in GCC 11's library.
void* operator new(std::size_t size, std::align_val_t alignment) {
    count_or_fail();
    const auto align = static_cast<std::size_t>(alignment);  // align_val_t is an enum
    // Rounding up below adds up to align - 1 to size; this check makes
    // sure that sum cannot overflow past the largest std::size_t.
    if (size > SIZE_MAX - align) throw std::bad_alloc();
    // Round size up to the next multiple of align: for align 64 and size
    // 100, (100 + 63) / 64 * 64 is 2 * 64 = 128. Integer division drops
    // the remainder, which is what makes this round up.
    const std::size_t rounded = (size + align - 1) / align * align;  // C11's aligned_alloc required this
    // rounded is 0 only for a zero-byte request; ask for one block then.
    if (void* memory = std::aligned_alloc(align, rounded == 0 ? align : rounded)) return memory;
    throw std::bad_alloc();
}

// The matching deletes. Memory from malloc and from aligned_alloc are
// both released with free, so all four forms do the same thing; the
// size and alignment arguments are not needed and are ignored.
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
void operator delete(void* memory, std::align_val_t) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t, std::align_val_t) noexcept { std::free(memory); }
// [/snippet:counting-new]
