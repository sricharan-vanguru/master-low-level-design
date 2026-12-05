#pragma once

#include <cstddef>
#include <deque>
#include <string>

// [snippet:versions]
// The last few saved texts, oldest first. It holds a std::deque and offers
// only the operations that keep the limit; it does not derive from the
// container, so no caller can add past the limit or depend on the deque.
// The invariant: size() is never more than limit_. Only add can grow the
// deque, and it drops the oldest first when the deque is full, so the
// invariant holds after every call. A std::deque removes from the front
// cheaply, without shifting the rest as a std::vector would.
class SavedVersions final {
public:
    explicit SavedVersions(std::size_t limit);  // throws std::invalid_argument for 0

    // The text is taken by value and moved into the deque.
    void add(std::string text);  // drops the oldest version when full
    std::size_t size() const { return versions_.size(); }
    // Forwards to the deque's at, which throws std::out_of_range for an
    // index of size() or more. The reference is to the stored text, so an
    // add that drops that version (the oldest, when full) leaves it dangling.
    const std::string& at(std::size_t index) const { return versions_.at(index); }  // 0 is the oldest
    const std::string& latest() const;  // throws std::out_of_range if nothing is saved

private:
    std::size_t limit_;
    std::deque<std::string> versions_;
};
// [/snippet:versions]
