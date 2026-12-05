// Tests of the order rules. This test links only the orders library: no
// database client, no adapter.
#include <map>
#include <optional>
#include <stdexcept>

#include "lld_test.hpp"
#include "order_repository.hpp"
#include "order_service.hpp"

// [snippet:fake]
namespace {
// An in-memory repository for tests. It is short because the interface
// speaks the orders module's language.
// It keeps orders in a std::map from id to Order, hands out ids 1, 2, 3,
// ..., and counts how many times save was called, so a test can check
// that a refused order saved nothing.
class MemoryOrderRepository final : public OrderRepository {
public:
    // ++last_id_ adds one first and then returns the new value: 1, 2, 3...
    int next_id() override { return ++last_id_; }
    void save(const Order& order) override {
        // Adds the order under its id, or replaces the one already there.
        // The map keeps its own copy of the order.
        orders_.insert_or_assign(order.id, order);
        ++saves_;
    }
    std::optional<Order> find(int id) const override {
        // map::find returns an iterator to the (id, order) pair, or end()
        // if the id is not there. found->second is the Order in the pair.
        // The two sides of ?: must have one type, hence the explicit
        // std::optional<Order>{...}, which copies the stored order.
        const auto found = orders_.find(id);
        return found == orders_.end() ? std::nullopt : std::optional<Order>{found->second};
    }
    int saves() const { return saves_; }

private:
    std::map<int, Order> orders_;
    int last_id_ = 0;
    int saves_ = 0;
};
}  // namespace
// [/snippet:fake]

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two values differ, and shows both; LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type of exception. They come
// from the site's small test header, lld_test.hpp. Each test builds its
// own fake repository and service, so no test sees another's orders.

// Two orders get different ids, and the first can be read back as it was
// placed: Kim, status placed, and 3 x 120 = 360 cents.
LLD_TEST(placing_stores_the_order_with_a_fresh_id) {
    MemoryOrderRepository repository;
    OrderService service{repository};
    const int first = service.place("Kim", {{"pen-blue", 3, 120}});
    const int second = service.place("Lee", {{"lamp-desk", 1, 2999}});
    LLD_CHECK(first != second);
    const Order stored = service.get(first);
    LLD_CHECK(stored.customer == "Kim");
    LLD_CHECK(stored.status == OrderStatus::placed);
    LLD_CHECK_EQ(total_cents(stored), 360);
}

// Four orders the rules refuse: no customer, no lines, a quantity of 0,
// and an empty SKU. None of them reached save, and none took an id, so
// the next good order is order 1.
LLD_TEST(a_refused_order_is_not_saved) {
    MemoryOrderRepository repository;
    OrderService service{repository};
    LLD_CHECK_THROWS(service.place("", {{"pen-blue", 1, 120}}), std::invalid_argument);
    LLD_CHECK_THROWS(service.place("Kim", {}), std::invalid_argument);
    LLD_CHECK_THROWS(service.place("Kim", {{"pen-blue", 0, 120}}), std::invalid_argument);
    LLD_CHECK_THROWS(service.place("Kim", {{"", 1, 120}}), std::invalid_argument);
    LLD_CHECK_EQ(repository.saves(), 0);
    // The refused orders did not use up any ids.
    LLD_CHECK_EQ(service.place("Kim", {{"pen-blue", 1, 120}}), 1);
}

// The two status rules, and proof that a refused change left the stored
// status as it was.
LLD_TEST(shipped_orders_cannot_be_cancelled_and_cancelled_ones_cannot_ship) {
    MemoryOrderRepository repository;
    OrderService service{repository};
    const int shipped = service.place("Kim", {{"pen-blue", 1, 120}});
    const int cancelled = service.place("Lee", {{"lamp-desk", 1, 2999}});
    service.ship(shipped);
    service.cancel(cancelled);
    LLD_CHECK_THROWS(service.cancel(shipped), std::logic_error);
    LLD_CHECK_THROWS(service.ship(cancelled), std::logic_error);
    LLD_CHECK(service.get(shipped).status == OrderStatus::shipped);
    LLD_CHECK(service.get(cancelled).status == OrderStatus::cancelled);
}

// An empty repository: every operation on id 42 throws std::out_of_range.
LLD_TEST(unknown_ids_are_refused) {
    MemoryOrderRepository repository;
    OrderService service{repository};
    LLD_CHECK_THROWS(service.get(42), std::out_of_range);
    LLD_CHECK_THROWS(service.cancel(42), std::out_of_range);
    LLD_CHECK_THROWS(service.ship(42), std::out_of_range);
}
// [/snippet:tests]
