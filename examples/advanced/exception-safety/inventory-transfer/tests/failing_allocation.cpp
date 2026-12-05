#include "failing_allocation.hpp"

#include <cstdlib>
#include <new>

// [snippet:failing-new]
// How many more allocations may succeed before one fails. 0 means "fail
// the next one", and -1 means "never fail". It is a plain global, read
// and written without a lock, so this only works in a single-threaded
// program. The unnamed namespace keeps it private to this file.
namespace {
int countdown = -1;   // -1: never fail
}  // namespace

void fault::fail_after(int allocations) noexcept { countdown = allocations; }
void fault::stop() noexcept { countdown = -1; }
bool fault::armed() noexcept { return countdown >= 0; }

// Replaces the global operator new for this test program only.
// Defining a function with exactly this signature replaces the standard
// library's version when the program is linked, so every `new` in the
// program, including the allocations inside std::string and std::map,
// comes here. Step by step:
//   1. If the countdown has reached 0, this is the call to fail: disarm
//      (set -1, so later calls work) and throw std::bad_alloc, as a real
//      out-of-memory failure would.
//   2. Otherwise count this call down, if a failure is armed.
//   3. Get the memory from std::malloc. A size of 0 is asked as 1,
//      because malloc(0) may return a null pointer, and operator new must
//      return a real pointer even for 0 bytes. If malloc itself fails,
//      throw, as the standard operator new does.
void* operator new(std::size_t size) {
    if (countdown == 0) {
        countdown = -1;
        throw std::bad_alloc();
    }
    if (countdown > 0) --countdown;
    if (void* memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc();
}

// Memory from malloc must go back through free, so the matching
// operator delete is replaced too, in both of its usual forms (the second
// is told the size, which free does not need).
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
// [/snippet:failing-new]
