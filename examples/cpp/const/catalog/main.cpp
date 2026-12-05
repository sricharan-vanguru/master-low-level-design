#include "catalog.hpp"

#include <iostream>

using lld::constness::Catalog;
using lld::constness::CatalogEntry;

// [snippet:report]
// Takes the catalog by const reference: it can only call const functions.
// size, total_copies, and find are all const, so every call compiles.
void print_report(const Catalog& catalog) {
    std::cout << catalog.size() << " titles, " << catalog.total_copies() << " copies\n";
    // Declare a variable inside the `if` and test it at once: a pointer
    // counts as true when it is not nullptr. So the body runs only if the
    // ISBN was found, and `entry` is visible only inside the if.
    if (const CatalogEntry* entry = catalog.find("978-0201485677")) {
        // `entry->title` reads a member through a pointer; read-only here.
        std::cout << "  found: " << entry->title << '\n';
    }
}
// [/snippet:report]

int main() {
    std::cout << std::boolalpha;
    // [snippet:usage]
    // Each brace list builds a CatalogEntry: isbn, title, copies.
    Catalog catalog;
    catalog.add({"978-0201485677", "Refactoring", 2});
    catalog.add({"978-0321125217", "Domain-Driven Design", 1});
    // Same ISBN as Refactoring, so add refuses it and returns false.
    std::cout << "duplicate added: " << catalog.add({"978-0201485677", "Copy", 1}) << '\n';
    print_report(catalog);  // 2 titles, 3 copies (2 + 1)

    // The one allowed change to an entry. It also empties the cached total.
    catalog.set_copies("978-0321125217", 4);
    print_report(catalog);  // 2 titles, 6 copies (2 + 4): recomputed
    // [/snippet:usage]
}
