// Tests of the adapter against the (simulated) database client, and a
// check that the new design stores exactly what the old one did.
#include <optional>
#include <stdexcept>
#include <string>

#include "before.hpp"
#include "kv_order_repository.hpp"
#include "kv_store.hpp"
#include "lld_test.hpp"
#include "order_service.hpp"

// [snippet:adapter-tests]
// These tests use the real adapter on a kv::Store (the in-memory stand-in
// for the database client). LLD_TEST, LLD_CHECK, LLD_CHECK_EQ, and
// LLD_CHECK_THROWS are the same test macros as in the rules' tests.

// Save an order with two lines and a shipped status, then find it: the
// Order that comes back equals the one saved (== compares every member,
// lines included). An id that was never saved finds nothing.
LLD_TEST(an_order_survives_a_round_trip) {
    kv::Store store;
    KvOrderRepository repository{store};
    const Order order{7, "Kim Park", {{"pen-blue", 3, 120}, {"notebook-a5", 1, 450}},
                      OrderStatus::shipped};
    repository.save(order);
    LLD_CHECK(repository.find(7) == order);
    LLD_CHECK(!repository.find(8).has_value());
}

// The id counter is kept in the store, not in the adapter object.
LLD_TEST(ids_continue_after_a_restart) {
    kv::Store store;
    // The inner braces make a scope: first_run is destroyed at the closing
    // brace, as if the program had stopped. The store lives on.
    {
        KvOrderRepository first_run{store};
        LLD_CHECK_EQ(first_run.next_id(), 1);
        LLD_CHECK_EQ(first_run.next_id(), 2);
    }
    KvOrderRepository second_run{store};  // same database, new process
    LLD_CHECK_EQ(second_run.next_id(), 3);
}

// Saving a customer with a newline, or a SKU with a space, is refused.
// Then the test writes bad data straight into the store, as a damaged
// database might hold: a row whose status "lost" is not a status, and a
// counter that is not a number. Reading either throws std::runtime_error.
LLD_TEST(what_the_row_format_cannot_hold_is_refused) {
    kv::Store store;
    KvOrderRepository repository{store};
    LLD_CHECK_THROWS(repository.save({1, "Kim\nPark", {{"pen", 1, 1}}, OrderStatus::placed}),
                     std::invalid_argument);
    LLD_CHECK_THROWS(repository.save({1, "Kim", {{"blue pen", 1, 1}}, OrderStatus::placed}),
                     std::invalid_argument);
    store.put("order/2", "Kim\nlost\n");
    LLD_CHECK_THROWS(repository.find(2), std::runtime_error);
    store.put("counter/order", "many");
    LLD_CHECK_THROWS(repository.next_id(), std::runtime_error);
}

// The same order placed and shipped through the old service and the new
// one, each with its own store. Afterwards both stores hold the same keys
// (keys("") lists every key) and, key by key, the same text.
LLD_TEST(the_new_design_stores_the_same_rows_as_the_old_one) {
    kv::Store old_store;
    before::OrderService old_service{old_store};
    kv::Store new_store;
    KvOrderRepository repository{new_store};
    OrderService new_service{repository};

    const int old_id = old_service.place("Kim", {{"pen-blue", 3, 120}});
    const int new_id = new_service.place("Kim", {{"pen-blue", 3, 120}});
    old_service.ship(old_id);
    new_service.ship(new_id);
    LLD_CHECK(old_store.keys("") == new_store.keys(""));
    for (const std::string& key : new_store.keys("")) {
        LLD_CHECK(old_store.get(key) == new_store.get(key));
    }
}
// [/snippet:adapter-tests]
