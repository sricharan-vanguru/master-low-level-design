// MOD-01 example: catalog implementation.
//
// Ownership and thread safety: see catalog.hpp.
#include "catalog.hpp"

#include <utility>

namespace lld::modeling {

bool Catalog::add(std::string copy_id, std::string title) {
    return copies_.try_emplace(std::move(copy_id), Copy{std::move(title)}).second;
}

bool Catalog::is_on_shelf(const std::string& copy_id) const {
    const auto found = copies_.find(copy_id);
    return found != copies_.end() && found->second.on_shelf;
}

bool Catalog::owns(const std::string& copy_id) const { return copies_.contains(copy_id); }

void Catalog::mark_lent(const std::string& copy_id) { copies_.at(copy_id).on_shelf = false; }

void Catalog::mark_returned(const std::string& copy_id) { copies_.at(copy_id).on_shelf = true; }

}  // namespace lld::modeling
