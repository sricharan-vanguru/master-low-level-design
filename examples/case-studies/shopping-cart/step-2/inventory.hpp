#pragma once

#include <map>
#include <vector>

#include "cart.hpp"
#include "ids.hpp"

namespace shop {

// [snippet:inventory]
// The answer to reserve. Short stock is a normal answer, not an
// exception: two customers can want the last kettle.
struct ReserveResult {
    bool ok = false;
    std::vector<Sku> short_skus;  // the SKUs without enough stock, if not ok
};

// Stock per SKU, in three piles: available to sell, reserved for an order
// that waits for payment, and sold. Units move between the piles and are
// never made or lost: available + reserved + sold is what was received.
// A concrete class, not an interface: it runs in our process, and a test
// uses the real one.
class Inventory {
public:
    // Throws std::invalid_argument for a quantity below one.
    void receive(const Sku& sku, int quantity);

    // All or nothing: reserves every line for the order, or nothing and
    // says which SKUs are short. Throws std::logic_error for an order that
    // already has a reservation, and std::invalid_argument for a quantity
    // below one. If it throws, nothing moved.
    [[nodiscard]] ReserveResult reserve(const OrderId& order, const std::vector<CartLine>& lines);
    // The order is paid: its reserved units are sold.
    void commit(const OrderId& order);
    // The order will not be paid: its reserved units are available again.
    void release(const OrderId& order);
    // commit and release throw std::logic_error for an order with no
    // reservation: a second commit or release is a bug in the caller.

    [[nodiscard]] int available(const Sku& sku) const { return count(available_, sku); }
    [[nodiscard]] int reserved(const Sku& sku) const { return count(reserved_, sku); }
    [[nodiscard]] int sold(const Sku& sku) const { return count(sold_, sku); }

private:
    // How many of the SKU are in the pile: 0 for a SKU it has never held.
    static int count(const std::map<Sku, int>& pile, const Sku& sku);
    // Moves the order's reserved units to another pile, and forgets the
    // reservation. Strong guarantee: if it throws, nothing moved.
    void move_reserved(const OrderId& order, std::map<Sku, int>& to);

    std::map<Sku, int> available_;
    std::map<Sku, int> reserved_;
    std::map<Sku, int> sold_;
    // What each order holds, so that commit and release know what to move.
    std::map<OrderId, std::map<Sku, int>> reservations_;  // per order, per SKU
};
// [/snippet:inventory]

}  // namespace shop
