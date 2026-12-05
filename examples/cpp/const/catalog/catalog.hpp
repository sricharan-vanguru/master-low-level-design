// CPP-04 example: a const-correct catalog. const member functions promise
// not to change the catalog's observable state; mutable is used only for a
// cache that callers cannot observe.
//
// Ownership: Catalog owns its entries by value. Pointers returned by find()
// stay valid until the next call to add().
// Thread safety: none. Even the const functions are not safe to call from
// several threads at once, because total_copies() may write its cache.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lld::constness {

struct CatalogEntry {
    std::string isbn;
    std::string title;
    int copies = 0;
};

// [snippet:catalog]
// The library's list of books. Each CatalogEntry (defined above) holds an
// ISBN, a title, and a number of copies. The functions that change the
// catalog (add, set_copies) are not const; the ones that only look at it
// (find, size, total_copies) are const, so a caller holding a
// const Catalog& can use those and nothing else.
// Invariant: ISBNs are unique and copies >= 0 for every entry.
class Catalog {
public:
    // Adds a new entry. `entry` is taken by value: the catalog keeps its own
    // copy, moved in (see catalog.cpp).
    // Returns false, and changes nothing, if the ISBN is already present or
    // copies is negative.
    bool add(CatalogEntry entry);
    // Changes the number of copies of one existing entry; the only way a
    // caller can change an entry after adding it. std::string_view is a
    // cheap read-only view of some text, so a string literal or a
    // std::string can be passed without copying it.
    // Returns false if no entry has this ISBN or copies is negative.
    bool set_copies(std::string_view isbn, int copies);

    // Read-only view of one entry, or nullptr. The caller cannot change the
    // entry through it, so the ISBN stays unique.
    // `const CatalogEntry*` reads "pointer to a const CatalogEntry": the
    // caller may read entry->title but not assign to it. nullptr is the
    // "no such entry" answer. The pointer points into the catalog's own
    // vector, so it stops being valid after a successful add (which may
    // move every entry to new memory) or when the catalog is destroyed.
    [[nodiscard]] const CatalogEntry* find(std::string_view isbn) const;
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    // Logically const: computes the total once and caches it.
    // The sum of `copies` over every entry. The caller cannot tell whether
    // the answer was computed now or remembered from last time, so the
    // function counts as not changing the catalog, and is marked const.
    [[nodiscard]] int total_copies() const;

private:
    std::vector<CatalogEntry> entries_;
    // Not part of the observable state; cleared whenever entries_ changes.
    // std::optional<int> is either empty ("no total worked out yet") or
    // holds the last total. `mutable` lets a const member function, here
    // total_copies, assign to it anyway.
    mutable std::optional<int> total_cache_;
};
// [/snippet:catalog]

}  // namespace lld::constness
