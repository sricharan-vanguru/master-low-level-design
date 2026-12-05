// CPP-07 example: breaking a shared_ptr cycle with weak_ptr.
//
// Ownership: a ReadingGroup owns its Readers (shared, because a reader may
// also be held elsewhere, for example by a mailing list). A Reader only
// observes its group through std::weak_ptr, so the group is destroyed when
// its last owner lets go. Thread safety: none.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace lld::smart {

// [snippet:fixed]
// Announces the name ReadingGroup, so Reader can refer to it before the
// class is fully defined further down.
class ReadingGroup;

// A member of a reading group. It needs to find its group, but must not
// keep the group alive, so it holds a std::weak_ptr: a pointer that knows
// whether the object still exists but is not counted as an owner.
class Reader {
public:
    // The shared_ptr is only read, so it comes in by const reference.
    // Initialising group_ from it makes a weak_ptr to the same group; the
    // group's owner count does not change.
    Reader(std::string name, const std::shared_ptr<ReadingGroup>& group)
        : name_(std::move(name)), group_(group) {}

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    // The group's book, or "(group closed)" if the group no longer exists.
    [[nodiscard]] std::string current_book() const;

private:
    std::string name_;
    std::weak_ptr<ReadingGroup> group_;  // observes; does not own
};

// A group reading one book. It owns its readers through shared_ptr
// (shared because a reader may also be held elsewhere). Ownership now
// runs one way only, group to reader, so there is no cycle.
class ReadingGroup {
public:
    explicit ReadingGroup(std::string book) : book_(std::move(book)) {}

    [[nodiscard]] const std::string& book() const noexcept { return book_; }
    // Takes a shared_ptr by value (one more owner) and moves it into the
    // vector, so no extra count update is needed.
    void add(std::shared_ptr<Reader> reader) { readers_.push_back(std::move(reader)); }
    [[nodiscard]] std::size_t size() const noexcept { return readers_.size(); }

private:
    std::string book_;
    std::vector<std::shared_ptr<Reader>> readers_;  // owns
};

// Defined here, after ReadingGroup is complete, because it calls book().
// `inline` lets this definition, written in a header, appear in every file
// that includes the header without a "defined twice" link error.
inline std::string Reader::current_book() const {
    // lock() gives a temporary owner, or null if the group is gone.
    // `if (declaration)` creates `group` and tests it: a shared_ptr counts
    // as true when it is not null. While `group` exists the group cannot be
    // destroyed, and the book title is copied into the returned string
    // before `group` goes away at the end of the if.
    if (const std::shared_ptr<ReadingGroup> group = group_.lock()) return group->book();
    return "(group closed)";
}
// [/snippet:fixed]

}  // namespace lld::smart
