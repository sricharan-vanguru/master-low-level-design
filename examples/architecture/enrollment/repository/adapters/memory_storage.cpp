#include "memory_storage.hpp"

#include <type_traits>

#include "staged_unit_of_work.hpp"

namespace adapters {

static_assert(std::is_nothrow_move_assignable_v<Tables>);

// The unit of work reads tables_ directly. Its keep function is a lambda
// that captures `this` (this storage): merged builds the new tables in a
// copy, then the move assignment, which cannot throw, puts them in place.
std::unique_ptr<store::UnitOfWork> MemoryStorage::begin() {
    return std::make_unique<StagedUnitOfWork>(
        tables_, [this](const Tables& changes) { tables_ = merged(tables_, changes); });
}

}  // namespace adapters
