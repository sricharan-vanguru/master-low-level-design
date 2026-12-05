#include "inventory.hpp"

#include <stdexcept>
#include <utility>

namespace shop {

void Inventory::receive(const Sku& sku, int quantity) {
    if (quantity < 1) throw std::invalid_argument("receive at least one unit");
    available_[sku] += quantity;  // [] adds the SKU at 0 the first time
}

int Inventory::count(const std::map<Sku, int>& pile, const Sku& sku) {
    const auto found = pile.find(sku);
    return found == pile.end() ? 0 : found->second;
}

// [snippet:reserve]
// Three stages: add up what is wanted, check all of it, then move it. The
// check comes before any move, so that a short SKU leaves every pile as it
// was: all or nothing.
ReserveResult Inventory::reserve(const OrderId& order, const std::vector<CartLine>& lines) {
    if (reservations_.count(order) != 0) throw std::logic_error("already reserved for " + order.str());
    std::map<Sku, int> wanted;  // per SKU, in case the lines name one twice
    for (const CartLine& line : lines) {
        if (line.quantity < 1) throw std::invalid_argument("reserve at least one unit of " + line.sku.str());
        wanted[line.sku] += line.quantity;
    }
    ReserveResult result;
    // A structured binding: each map entry is a (key, value) pair, named
    // sku and quantity here.
    for (const auto& [sku, quantity] : wanted) {  // check every SKU before moving any
        if (available(sku) < quantity) result.short_skus.push_back(sku);
    }
    if (!result.short_skus.empty()) return result;
    // Everything that can throw happens before a unit moves: an exception
    // leaves at most a few zero counts behind.
    // try_emplace adds a 0 count only for a SKU not there yet.
    for (const auto& [sku, quantity] : wanted) reserved_.try_emplace(sku, 0);
    // wanted is moved from here on: the loop below reads it through the map.
    reservations_.emplace(order, std::move(wanted));
    for (const auto& [sku, quantity] : reservations_.at(order)) {
        available_[sku] -= quantity;  // entries that exist: no allocation
        reserved_[sku] += quantity;
    }
    result.ok = true;
    return result;
}
// [/snippet:reserve]

// The shared half of commit and release, which differ only in the pile
// the units go to. Like reserve, it does everything that can throw (no
// reservation, or no memory for a new count) before it moves a unit.
void Inventory::move_reserved(const OrderId& order, std::map<Sku, int>& to) {
    const auto found = reservations_.find(order);
    if (found == reservations_.end()) throw std::logic_error("nothing reserved for " + order.str());
    for (const auto& [sku, quantity] : found->second) to.try_emplace(sku, 0);  // may throw; nothing moved yet
    for (const auto& [sku, quantity] : found->second) {
        reserved_[sku] -= quantity;
        to[sku] += quantity;
    }
    reservations_.erase(found);  // a second commit or release now throws
}

void Inventory::commit(const OrderId& order) { move_reserved(order, sold_); }

void Inventory::release(const OrderId& order) { move_reserved(order, available_); }

}  // namespace shop
