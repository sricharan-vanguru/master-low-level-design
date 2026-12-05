#include "catalog.hpp"

#include <algorithm>
#include <utility>

namespace lld::constness {

// [snippet:catalog-impl]
// Check both rules first, then change. `find(...) != nullptr` means "an
// entry with this ISBN already exists". A non-const function such as add
// may call the const function find. std::move hands the entry's strings to
// the new vector element instead of copying them. Then the cached total is
// thrown away (reset() empties the optional), because it may now be wrong.
bool Catalog::add(CatalogEntry entry) {
    if (entry.copies < 0 || find(entry.isbn) != nullptr) return false;
    entries_.push_back(std::move(entry));
    total_cache_.reset();
    return true;
}

bool Catalog::set_copies(std::string_view isbn, int copies) {
    if (copies < 0) return false;
    // Searches again rather than const_cast-ing the result of find().
    // std::find_if walks from begin() to end() and stops at the first
    // element for which the lambda returns true. The lambda's [isbn] copies
    // the view into the lambda (cheap: a view is just a pointer and a
    // length) so its body can compare against it. The result `it` is an
    // iterator: a position in the vector that can be used to reach and
    // change that element. Here `auto` stands for the vector's iterator type.
    auto it = std::find_if(entries_.begin(), entries_.end(),
                           [isbn](const CatalogEntry& e) { return e.isbn == isbn; });
    if (it == entries_.end()) return false;  // end() means "not found"
    it->copies = copies;   // `it->` reaches the element, like a pointer
    total_cache_.reset();  // the total depends on copies, so forget it
    return true;
}

// A const function, so `entries_` is const in here: the loop variable can
// be a const reference (a plain CatalogEntry& would not compile). Because
// it is a reference, not a copy, &entry is the address of the element
// inside the vector, returned as a pointer to const.
const CatalogEntry* Catalog::find(std::string_view isbn) const {
    for (const CatalogEntry& entry : entries_) {
        if (entry.isbn == isbn) return &entry;  // first match: stop looking
    }
    return nullptr;  // looked at every entry: none has this ISBN
}

// Compute on the first call, remember, and answer from memory until a
// change empties the cache. `!total_cache_` is true when the optional is
// empty. `*total_cache_` reads the int stored inside it.
int Catalog::total_copies() const {
    if (!total_cache_) {
        int total = 0;
        for (const CatalogEntry& entry : entries_) total += entry.copies;
        total_cache_ = total;  // allowed in a const function: the member is mutable
    }
    return *total_cache_;
}
// [/snippet:catalog-impl]

}  // namespace lld::constness
