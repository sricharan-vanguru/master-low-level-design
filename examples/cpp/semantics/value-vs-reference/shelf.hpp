// CPP-03 example: the same type passed by value, by reference, and by
// reference to const, and what each choice means for the caller.
//
// Ownership: Shelf owns its titles by value; copying a Shelf copies them.
// Thread safety: none.
#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace lld::semantics {

// [snippet:shelf]
// A value type: copying a Shelf gives an independent Shelf.
// A Shelf is a list of book titles. It writes no copy code of its own, so
// C++ generates it: copying a Shelf copies its std::vector, and copying
// the vector copies every string in it. The copy shares nothing with the
// original, so changing one never changes the other.
class Shelf {
public:
    // Adds one title at the end. `title` is the function's own string (it is
    // taken by value, so it was copied or built from the caller's argument),
    // so std::move hands its characters to the new vector element instead
    // of copying them again.
    void add(std::string title) { titles_.push_back(std::move(title)); }
    [[nodiscard]] std::size_t size() const noexcept { return titles_.size(); }
    // Lets callers read every title without copying the list: the result
    // is a const reference to the Shelf's own vector. It is a borrowed view,
    // not a copy, so it depends on the Shelf:
    // Valid only while this Shelf is alive and unchanged.
    [[nodiscard]] const std::vector<std::string>& titles() const noexcept { return titles_; }

private:
    std::vector<std::string> titles_;
};
// [/snippet:shelf]

// [snippet:parameters]
// `inline` lets a function be defined in a header that several .cpp files
// include, without a "defined more than once" error when they are linked.
//
// By value: the function gets its own copy; the caller's Shelf is untouched.
// The copy is made when the function is called and destroyed when it
// returns, so the "Draft" title exists only inside this function. Returns
// the size of the copy: one more than the caller's Shelf.
inline std::size_t size_after_adding_draft(Shelf shelf) {
    shelf.add("Draft");
    return shelf.size();
}

// By reference: the function works on the caller's Shelf and may change it.
// `Shelf& shelf` makes `shelf` another name for the caller's object, so
// both titles land on the caller's Shelf. Nothing is copied.
inline void add_classics(Shelf& shelf) {
    shelf.add("Middlemarch");
    shelf.add("Bleak House");
}

// By reference to const: no copy, and no changes allowed.
// Counts the titles that are at least `min_length` characters long. Only
// const member functions (size, titles) can be called on `shelf` here;
// a call to shelf.add(...) would not compile.
inline std::size_t count_long_titles(const Shelf& shelf, std::size_t min_length) {
    std::size_t count = 0;
    // A range-for: visit each string in the vector, in order. `title` is a
    // const reference to each one in turn, so no string is copied.
    for (const std::string& title : shelf.titles()) {
        if (title.size() >= min_length) ++count;  // size() is the number of characters
    }
    return count;
}
// [/snippet:parameters]

}  // namespace lld::semantics
