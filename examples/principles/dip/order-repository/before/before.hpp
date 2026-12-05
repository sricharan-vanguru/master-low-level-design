#pragma once

#include <string>
#include <vector>

#include "kv_store.hpp"
#include "order.hpp"

// The first version. It reuses Order and OrderLine so that the comparison
// is about the service alone.
namespace before {

// [snippet:before]
// The order rules call the database client directly, and know its keys
// and the text format of its rows.
// The four operations are the same as in the new design; the difference
// is inside them. kv::Store is the database client itself (from
// kv_store.hpp), so this header, and every file that includes it, depends
// on the database library.
class OrderService final {
public:
    // The store is injected, but it is the concrete database client.
    explicit OrderService(kv::Store& store);

    // Returns the new order's id. customer and lines are taken by value:
    // the caller's strings and vector are copied (or moved) in.
    int place(std::string customer, std::vector<OrderLine> lines);
    void cancel(int id);
    void ship(int id);
    Order get(int id) const;

private:
    kv::Store& store_;  // not owned; the store must outlive the service
};
// [/snippet:before]

}  // namespace before
