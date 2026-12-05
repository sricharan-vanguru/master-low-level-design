// Smoke example for the C++ validation pipeline (used by ORI-05).
//
// Ownership: ReadingList owns its titles by value (std::string in a
// std::vector). titles() returns a const reference that is valid as long as
// the list exists; a reference or iterator to one title may be invalidated
// by the next add. Not thread-safe; use from one thread.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace lld::orientation {

// [snippet:reading-list]
// A list of book titles to read, in the order they were added.
// Invariant: titles are non-empty and unique. Every function below keeps
// that rule true, so code using a ReadingList never has to check it.
class ReadingList {
public:
    // Adds a title to the end of the list. Returns false (and changes
    // nothing) if the title is empty or already present, true if added.
    // `const std::string&` passes the caller's string by reference, so it
    // is not copied on the way in, and `const` promises add will not change
    // it. push_back makes the one copy the list keeps. A string literal,
    // as in add("Design Patterns"), is first turned into a temporary
    // std::string for the reference to refer to.
    bool add(const std::string& title);

    // True if the title is in the list. The `const` after the brackets
    // promises that asking does not change the list.
    [[nodiscard]] bool contains(const std::string& title) const;
    // How many titles there are. noexcept: it cannot throw.
    [[nodiscard]] std::size_t size() const noexcept { return titles_.size(); }
    // Read-only access to every title, without copying them. The reference
    // is valid as long as the list exists, and shows later changes; a
    // reference or iterator to one title may be invalidated by the next add.
    [[nodiscard]] const std::vector<std::string>& titles() const noexcept { return titles_; }

private:
    // The titles themselves, owned by the list. Private, so the only way
    // to add one is through add, which checks the invariant.
    std::vector<std::string> titles_;
};
// [/snippet:reading-list]

}  // namespace lld::orientation
