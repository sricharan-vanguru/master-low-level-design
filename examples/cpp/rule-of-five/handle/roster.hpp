// CPP-09 exercise answer: the Rule-of-Five Roster from the lesson, rewritten
// to follow the Rule of Zero.
//
// Ownership: Roster owns its names by value, through std::vector.
// Thread safety: none; a Roster is not synchronized.
#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace lld::rule5 {

// [snippet:roster]
// No destructor, no copy or move operations: std::vector and std::string
// already copy, move, and release correctly, so the defaults do too.
class Roster {
public:
    // By value, then moved into the vector: one copy at most, made by the
    // caller only if they pass a named string.
    void add(std::string name) { names_.push_back(std::move(name)); }
    [[nodiscard]] std::size_t size() const noexcept { return names_.size(); }
    // Throws std::out_of_range if index >= size().
    [[nodiscard]] const std::string& at(std::size_t index) const { return names_.at(index); }

private:
    std::vector<std::string> names_;
};
// [/snippet:roster]

}  // namespace lld::rule5
