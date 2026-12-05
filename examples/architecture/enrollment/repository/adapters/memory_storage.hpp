#pragma once

#include <memory>

#include "repositories.hpp"
#include "tables.hpp"

namespace adapters {

// [snippet:memory]
// Keeps everything in memory: for tests, and for programs that need no
// persistence. Commit builds the merged tables first and then moves them
// into place, a move that cannot throw, so a failed commit changes nothing.
// Each begin() makes a new StagedUnitOfWork that reads tables_ and whose
// keep function replaces tables_ with the merged result. The units of work
// point at this object, so it must outlive every one of them.
class MemoryStorage final : public store::Storage {
public:
    std::unique_ptr<store::UnitOfWork> begin() override;

private:
    Tables tables_;  // everything committed so far; starts empty
};
// [/snippet:memory]

}  // namespace adapters
