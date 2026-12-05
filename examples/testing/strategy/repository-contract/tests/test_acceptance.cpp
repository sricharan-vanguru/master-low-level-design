// The acceptance criteria, one or more tests each, run against the
// service with an in-memory store, a manual clock, and listed codes.

#include "service.hpp"
#include "store.hpp"
#include "support.hpp"

#include <lld_test.hpp>

#include <string>
#include <vector>

using namespace std::chrono_literals;
using lockers::DropOffService;
using lockers::MemoryStore;
using lockers::Size;
using lockers::testing::ListCodes;
using lockers::testing::ManualClock;
using lockers::testing::outcome;

namespace {

const std::vector<lockers::Compartment> bank{
    {1, Size::small}, {2, Size::medium}, {3, Size::medium}, {4, Size::large}};

// [snippet:fixture]
// Everything a test needs, built fresh for each one.
// Members are built in the order they are written, so the store, clock,
// and codes exist before the service that refers to them, and are
// destroyed after it. A test writes `Locker locker;` and reaches each
// part by name: locker.service to act, locker.store and locker.clock to
// look and to move time. The clock starts at minute 1000; the codes are
// handed out in order, so the first drop-off always gets "AAAAAA".
struct Locker {
    MemoryStore store;
    ManualClock clock{1000min};
    ListCodes codes{{"AAAAAA", "BBBBBB", "CCCCCC", "DDDDDD", "EEEEEE"}};
    DropOffService service{bank, store, clock, codes};  // copies the bank
};
// [/snippet:fixture]

}  // namespace

// [snippet:acceptance-tests]
// LLD_CHECK_EQ(actual, expected) fails if the two are not equal, and then
// prints both values, which is why outcome() turns each result into
// readable text such as "compartment 1". Each drop-off below reserves a
// compartment, so the next small parcel finds compartment 1 already taken.
LLD_TEST(ac1_each_parcel_gets_the_smallest_free_compartment_it_fits) {
    Locker locker;
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::small)), "compartment 1");
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::small)), "compartment 2");
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::large)), "compartment 4");
}

// Fill the only large compartment, then ask for another: the reply is
// "no space", and the store still holds just the first reservation.
LLD_TEST(ac2_when_nothing_fits_the_courier_is_told_and_nothing_is_reserved) {
    Locker locker;
    // drop_off is [[nodiscard]]; static_cast<void> says "result not needed
    // here" on purpose. This takes compartment 4.
    static_cast<void>(locker.service.drop_off(Size::large));
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::large)), "no space");
    LLD_CHECK_EQ(locker.store.all().size(), std::size_t{1});
}

// The first pick-up opens the door; the second finds no such code, and
// the compartment can be reserved again.
LLD_TEST(ac3_a_code_opens_its_compartment_once) {
    Locker locker;
    static_cast<void>(locker.service.drop_off(Size::medium));  // AAAAAA, compartment 2
    LLD_CHECK_EQ(outcome(locker.service.pick_up("AAAAAA")), "opens 2");
    LLD_CHECK_EQ(outcome(locker.service.pick_up("AAAAAA")), "unknown code");
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::medium)), "compartment 2");  // free again
}

// A made-up code is refused, and the real reservation is left alone.
LLD_TEST(ac3_a_code_that_was_never_issued_opens_nothing) {
    Locker locker;
    static_cast<void>(locker.service.drop_off(Size::small));
    LLD_CHECK_EQ(outcome(locker.service.pick_up("ZZZZZZ")), "unknown code");
    LLD_CHECK_EQ(locker.store.all().size(), std::size_t{1});
}

// The deadline is minute 1000 + 4320 = 5320; this picks up at 5319.
LLD_TEST(ac4_a_code_still_works_a_minute_before_72_hours) {
    Locker locker;
    static_cast<void>(locker.service.drop_off(Size::small));  // AAAAAA, compartment 1
    locker.clock.advance(72h - 1min);
    LLD_CHECK_EQ(outcome(locker.service.pick_up("AAAAAA")), "opens 1");
}

// At exactly 72 hours both codes have expired. The refused pick-up does
// not free anything; release_expired() frees both compartments, and a new
// small parcel gets compartment 1 again.
LLD_TEST(ac4_after_72_hours_the_code_fails_and_the_compartment_is_released) {
    Locker locker;
    static_cast<void>(locker.service.drop_off(Size::small));  // compartment 1, AAAAAA
    static_cast<void>(locker.service.drop_off(Size::small));  // compartment 2, BBBBBB
    locker.clock.advance(72h);
    LLD_CHECK_EQ(outcome(locker.service.pick_up("AAAAAA")), "expired");
    LLD_CHECK_EQ(locker.service.release_expired(), 2);
    LLD_CHECK(locker.store.all().empty());
    LLD_CHECK_EQ(outcome(locker.service.drop_off(Size::small)), "compartment 1");
}
// [/snippet:acceptance-tests]

// [snippet:edge-tests]
// Not in the acceptance criteria, but the design made a promise: a code
// in use is never issued twice.
// The list repeats "AAAAAA" on purpose. The second drop-off draws it,
// finds it in use, and draws again, getting "BBBBBB". std::get reads the
// Reservation out of the variant; it would throw std::bad_variant_access
// if the result were a Refusal instead, and the test runner counts an
// exception that escapes a test as a failure.
LLD_TEST(a_code_already_in_use_is_skipped) {
    MemoryStore store;
    ManualClock clock{0min};
    ListCodes codes{{"AAAAAA", "AAAAAA", "BBBBBB"}};
    DropOffService service{bank, store, clock, codes};
    static_cast<void>(service.drop_off(Size::small));
    const auto second = service.drop_off(Size::small);
    LLD_CHECK_EQ(std::get<lockers::Reservation>(second).code, std::string("BBBBBB"));
}

// Six copies of one code: the first drop-off uses one, and the second
// draws the other five, all in use, so it gives up with
// std::runtime_error. LLD_CHECK_THROWS(expression, type) fails unless the
// expression throws that type. The last check proves the failed drop-off
// stored nothing.
LLD_TEST(a_code_source_that_only_repeats_is_an_error_and_reserves_nothing) {
    MemoryStore store;
    ManualClock clock{0min};
    ListCodes codes{{"AAAAAA", "AAAAAA", "AAAAAA", "AAAAAA", "AAAAAA", "AAAAAA"}};
    DropOffService service{bank, store, clock, codes};
    static_cast<void>(service.drop_off(Size::small));
    LLD_CHECK_THROWS(service.drop_off(Size::small), std::runtime_error);
    LLD_CHECK_EQ(store.all().size(), std::size_t{1});
}
// [/snippet:edge-tests]
