#pragma once

// The contract of ReservationStore, as tests. Every implementation runs
// all of them: a new implementation passes this file, or it is not a
// ReservationStore, whatever it inherits from.

#include "store.hpp"

#include <lld_test.hpp>

#include <functional>
#include <memory>
#include <stdexcept>

namespace lockers::testing {

// [snippet:contract]
using StoreFactory = std::function<std::unique_ptr<ReservationStore>()>;  // makes a new store

inline void check_store_contract(const StoreFactory& fresh) {  // fresh: called once per block
    using namespace std::chrono_literals;
    const Reservation a{"ABC234", 2, 600min};  // code, compartment, deadline
    const Reservation b{"XYZ789", 1, 900min};

    {  // An empty store has nothing to find or remove.
        const auto store = fresh();  // unique_ptr: freed at the `}`
        LLD_CHECK(store->all().empty());
        LLD_CHECK(!store->find("ABC234"));
        LLD_CHECK(!store->remove("ABC234"));
    }
    {  // What is added can be found, exactly as it was added.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK(store->find("ABC234") == a);  // true only if found and equal
    }
    {  // Codes match exactly: no prefixes, no case folding.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK(!store->find("ABC23"));
        LLD_CHECK(!store->find("abc234"));
    }
    {  // A second reservation for a code in use is refused, and changes nothing.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK_THROWS(store->add({"ABC234", 3, 999min}), AlreadyReserved);  // same code
        LLD_CHECK(store->find("ABC234") == a);
        LLD_CHECK_EQ(store->all().size(), std::size_t{1});
    }
    {  // So is a second reservation for a compartment in use.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK_THROWS(store->add({"NEW567", 2, 999min}), AlreadyReserved);  // same compartment
        LLD_CHECK(!store->find("NEW567"));
        LLD_CHECK(store->find("ABC234") == a);
        LLD_CHECK_EQ(store->all().size(), std::size_t{1});
    }
    {  // A code that could not be stored as one word is refused.
        const auto store = fresh();
        LLD_CHECK_THROWS(store->add({"", 1, 600min}), std::invalid_argument);  // empty code
        LLD_CHECK_THROWS(store->add({"AB CD", 1, 600min}), std::invalid_argument);  // has a space
        LLD_CHECK(store->all().empty());
    }
    {  // A reservation is removed once; the second attempt finds nothing.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK(store->remove("ABC234"));
        LLD_CHECK(!store->remove("ABC234"));
        LLD_CHECK(!store->find("ABC234"));
    }
    {  // Once removed, the code and the compartment can be used again.
        const auto store = fresh();
        store->add(a);
        LLD_CHECK(store->remove("ABC234"));
        const Reservation same_compartment{"NEW567", 2, 999min};
        store->add(same_compartment);
        store->add({"ABC234", 3, 999min});  // the old code, now free
        LLD_CHECK(store->find("NEW567") == same_compartment);
        LLD_CHECK_EQ(store->all().size(), std::size_t{2});
    }
    {  // all() is in compartment order, whatever order things were added in.
        const auto store = fresh();
        store->add(a);
        store->add(b);
        const std::vector<Reservation> everything = store->all();  // its own vector, by value
        LLD_CHECK_EQ(everything.size(), std::size_t{2});
        LLD_CHECK(everything.at(0) == b);
        LLD_CHECK(everything.at(1) == a);
    }
}
// [/snippet:contract]

}  // namespace lockers::testing
