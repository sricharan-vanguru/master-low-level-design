// MOD-01 example: the catalog knows which copies the library owns and
// whether each one is on the shelf.
//
// Ownership: Catalog owns its Copy values. Thread safety: none; use from
// one thread.
#pragma once

#include <map>
#include <string>

namespace lld::modeling {

// [snippet:catalog]
// One physical copy of a book: its title, and whether it is on the shelf
// right now. A plain struct, because the Catalog is the only class that
// changes it. A new copy starts on the shelf.
struct Copy {
    std::string title;
    bool on_shelf = true;
};

// Knows: every copy, by copy ID, and whether it is on the shelf.
// Does: adds copies, and records a copy leaving or returning to the shelf.
class Catalog {
public:
    // Returns false, changing nothing, if copy_id is already in use.
    // Otherwise stores a new Copy, on the shelf, and returns true.
    bool add(std::string copy_id, std::string title);

    // False for a copy the library does not own, as well as for one that
    // is out: an unknown copy is not on the shelf either.
    [[nodiscard]] bool is_on_shelf(const std::string& copy_id) const;
    // True if a copy with this ID was ever added.
    [[nodiscard]] bool owns(const std::string& copy_id) const;

    // Precondition: owns(copy_id). Throws std::out_of_range otherwise.
    // Each one sets on_shelf (false when lent, true when returned). They do
    // not check the old value: knowing whether a copy may be lent is the
    // LoanDesk's job, not the catalog's.
    void mark_lent(const std::string& copy_id);
    void mark_returned(const std::string& copy_id);

private:
    // Copies looked up by copy ID ("C-1" -> {"Dune", true}). A std::map
    // keeps each key once, so two copies can never share an ID. std::less<>
    // makes the comparison "transparent": a lookup could pass another
    // string type, such as std::string_view, without building a std::string.
    std::map<std::string, Copy, std::less<>> copies_;
};
// [/snippet:catalog]

}  // namespace lld::modeling
