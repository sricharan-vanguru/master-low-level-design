#pragma once

// Makes one future allocation fail, for testing failure paths.
namespace fault {

// After `allocations` more successful calls to operator new, the next one
// throws std::bad_alloc. Then allocation works normally again.
void fail_after(int allocations) noexcept;
void stop() noexcept;
// True if the armed failure has not happened yet.
bool armed() noexcept;

}  // namespace fault
