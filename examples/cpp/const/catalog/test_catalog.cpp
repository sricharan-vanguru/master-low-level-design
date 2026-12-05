#include "catalog.hpp"

#include <lld_test.hpp>

#include <type_traits>

using lld::constness::Catalog;
using lld::constness::CatalogEntry;

// [snippet:tests]
// LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ come from the site's test header,
// lld_test.hpp (explained with the first lesson's tests).

// Both halves of the invariant: a second "isbn-1" and a negative count
// are each refused, so only the first entry is in the catalog.
LLD_TEST(rejects_duplicate_isbn_and_negative_copies) {
    Catalog catalog;
    LLD_CHECK(catalog.add({"isbn-1", "Refactoring", 2}));
    LLD_CHECK(!catalog.add({"isbn-1", "Another", 1}));
    LLD_CHECK(!catalog.add({"isbn-2", "Negative", -1}));
    LLD_CHECK_EQ(catalog.size(), std::size_t{1});
}

// The cache's obligation: after every kind of change (add, set_copies)
// the total must be recomputed, not the stale one returned. Each
// total_copies() call after a change would give the old number if that
// change forgot to reset the cache.
LLD_TEST(cached_total_follows_changes) {
    Catalog catalog;
    catalog.add({"isbn-1", "Refactoring", 2});
    LLD_CHECK_EQ(catalog.total_copies(), 2);  // fills the cache
    catalog.add({"isbn-2", "Domain-Driven Design", 3});
    LLD_CHECK_EQ(catalog.total_copies(), 5);
    LLD_CHECK(catalog.set_copies("isbn-1", 0));
    LLD_CHECK_EQ(catalog.total_copies(), 3);
}

// find gives a pointer to the stored entry when the ISBN exists, and
// nullptr when it does not.
LLD_TEST(find_returns_read_only_entry_or_null) {
    Catalog catalog;
    catalog.add({"isbn-1", "Refactoring", 2});
    const CatalogEntry* entry = catalog.find("isbn-1");
    LLD_CHECK(entry != nullptr);
    LLD_CHECK_EQ(entry->title, std::string("Refactoring"));
    LLD_CHECK(catalog.find("missing") == nullptr);
}

// The compiler enforces the contract: find() gives read-only access.
// Read it inside out. std::declval<Catalog&>() pretends to have a
// (non-const) Catalog, without making one; .find("") is a call on it;
// decltype(...) is the type that call would return, worked out at compile
// time without running anything. std::is_same_v checks that type is exactly
// const CatalogEntry*. If someone changed find to return a writable
// CatalogEntry*, this line would stop the build.
static_assert(std::is_same_v<decltype(std::declval<Catalog&>().find("")), const CatalogEntry*>);
// [/snippet:tests]

LLD_TEST(set_copies_rejects_unknown_isbn_and_negative_value) {
    Catalog catalog;
    catalog.add({"isbn-1", "Refactoring", 2});
    LLD_CHECK(!catalog.set_copies("missing", 1));
    LLD_CHECK(!catalog.set_copies("isbn-1", -3));
    LLD_CHECK_EQ(catalog.total_copies(), 2);
}
