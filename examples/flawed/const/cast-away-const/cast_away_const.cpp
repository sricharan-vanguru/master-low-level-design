// FLAWED (intentional), CPP-04: const_cast removes the read-only promise of
// Catalog::find() and changes an entry behind the catalog's back. The ISBN
// is no longer unique and the cached total is stale. The entries are
// elements of a std::vector, not const objects, so the write is not undefined
// behaviour; writing to an object defined const would be. Compiled but never
// run as a test. Corrected version:
// use Catalog::set_copies() (cpp/const/catalog).
#include "catalog.hpp"

#include <iostream>

using lld::constness::Catalog;
using lld::constness::CatalogEntry;

// [snippet:cast]
// The signature promises "I only read the catalog" (const Catalog&). The
// body breaks that promise. In this program the catalog already holds
// "isbn-1" and "isbn-2", and total_copies() has been called, so the cached
// total (3) is filled in.
void quick_fix(const Catalog& catalog) {
    // "find() only gives me a const pointer, so I'll cast the const away."
    // catalog.find returns const CatalogEntry*. const_cast<CatalogEntry*>
    // produces the same address with the read-only promise removed, so the
    // compiler now allows writes through it. It does not copy the entry:
    // `entry` points straight at the element inside the catalog's vector.
    auto* entry = const_cast<CatalogEntry*>(catalog.find("isbn-2"));
    if (entry != nullptr) {
        // Each write goes around the class's checks. add() would have
        // refused a duplicate ISBN, and set_copies() would have reset the
        // cache; neither runs here.
        entry->isbn = "isbn-1";  // now two entries share an ISBN
        entry->copies = 10;      // and total_copies() still returns the old total
    }
}
// [/snippet:cast]

int main() {
    Catalog catalog;
    catalog.add({"isbn-1", "Refactoring", 2});
    catalog.add({"isbn-2", "Domain-Driven Design", 1});
    std::cout << catalog.total_copies() << '\n';
    quick_fix(catalog);
    std::cout << catalog.total_copies() << '\n';
}
