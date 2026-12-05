#include "store_contract.hpp"

#include <lld_test.hpp>

#include <memory>

// [snippet:memory-contract]
// The factory is a lambda, `[] { ... }`, a small unnamed function written
// in place. It captures nothing and returns a new, empty MemoryStore each
// time it is called. std::make_unique<MemoryStore>() returns a
// std::unique_ptr<MemoryStore>, which converts to the
// std::unique_ptr<ReservationStore> that a StoreFactory must return.
LLD_TEST(memory_store_keeps_the_store_contract) {
    lockers::testing::check_store_contract([] { return std::make_unique<lockers::MemoryStore>(); });
}
// [/snippet:memory-contract]
