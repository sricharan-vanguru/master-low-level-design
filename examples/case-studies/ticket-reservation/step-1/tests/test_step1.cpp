// Step 1 tests: seats, holds, expiry, idempotent confirmation, the stubbed
// payment, and real threads. Tests are named after the acceptance criteria
// on the CS-10 page (ac_<group>_<number>). Group 6 uses real threads; the
// CMake label `concurrency` makes the tsan preset run this file.

#include <chrono>
#include <cstddef>
#include <future>
#include <latch>
#include <map>
#include <ostream>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "booking_service.hpp"
#include "lld_test.hpp"
#include "payment.hpp"

using namespace tickets;
using namespace std::chrono;

namespace tickets {
std::ostream& operator<<(std::ostream& out, SeatState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, HoldError error) { return out << to_string(error); }
std::ostream& operator<<(std::ostream& out, ConfirmError error) { return out << to_string(error); }
std::ostream& operator<<(std::ostream& out, SeatId seat) { return out << to_string(seat); }
}  // namespace tickets

namespace {

const TimePoint start = sys_days{2026y / 12 / 5} + 19h;
const std::string card = "card-ok";
const std::string bad_card = "card-declined";

// [snippet:world]
// One show "s" of 2 rows of 4 seats at $10.00 each, holds of 300 seconds,
// a manual clock, and a fake gateway that declines bad_card.
struct World {
    ManualClock clock{start};
    FakePaymentGateway payments;
    BookingService service{clock, payments, 300s};

    explicit World(int rows = 2, int per_row = 4) {
        payments.decline(bad_card);
        service.add_show("s", rows, per_row, 1000);
    }
    Show& show() { return *service.find("s"); }
    HoldResult hold(const std::vector<SeatId>& seats) { return service.hold("s", seats); }
    ConfirmResult confirm(const RequestId& request, HoldId hold_id,
                          const std::string& with = card) {
        return service.confirm(request, "s", hold_id, with);
    }
    SeatState state(SeatId seat) { return service.state_of("s", seat).value(); }
};
// [/snippet:world]

}  // namespace

// ---- 1. Seats and their states ---------------------------------------

LLD_TEST(ac_1_1_a_new_show_has_every_seat_available) {
    World world(3, 5);
    LLD_CHECK_EQ(world.show().count(SeatState::available), std::size_t{15});
    LLD_CHECK_EQ(world.state({'C', 5}), SeatState::available);
    LLD_CHECK(!world.service.state_of("s", {'D', 1}).has_value());
    LLD_CHECK(!world.service.state_of("nope", {'A', 1}).has_value());
}

// [snippet:state-tests]
LLD_TEST(ac_1_2_a_seat_moves_only_along_legal_transitions) {
    using enum SeatState;
    LLD_CHECK(can_move(available, held));
    LLD_CHECK(can_move(held, available));
    LLD_CHECK(can_move(held, booked));
    LLD_CHECK(!can_move(available, available));
    LLD_CHECK(!can_move(available, booked));  // never booked without a hold
    LLD_CHECK(!can_move(held, held));
    LLD_CHECK(!can_move(booked, available));  // no cancellation in step 1
    LLD_CHECK(!can_move(booked, held));
    LLD_CHECK(!can_move(booked, booked));

    Seat seat;
    LLD_CHECK_THROWS(seat.book(), std::logic_error);
    LLD_CHECK_THROWS(seat.release(), std::logic_error);
    seat.hold(HoldId{7});
    LLD_CHECK_THROWS(seat.hold(HoldId{8}), std::logic_error);
    LLD_CHECK_EQ(seat.holder().value, std::uint64_t{7});  // the failed hold changed nothing
    seat.book();
    LLD_CHECK_THROWS(seat.release(), std::logic_error);
    LLD_CHECK_EQ(seat.state(), booked);
}
// [/snippet:state-tests]

LLD_TEST(ac_1_3_a_bad_layout_or_a_repeated_show_is_refused) {
    World world;
    LLD_CHECK_THROWS(world.service.add_show("s", 1, 1, 100), std::invalid_argument);
    LLD_CHECK_THROWS(world.service.add_show("t", 0, 4, 100), std::invalid_argument);
    LLD_CHECK_THROWS(world.service.add_show("t", 27, 4, 100), std::invalid_argument);
    LLD_CHECK_THROWS(world.service.add_show("t", 2, 100, 100), std::invalid_argument);
    LLD_CHECK_THROWS(world.service.add_show("t", 2, 4, -1), std::invalid_argument);
    LLD_CHECK(world.service.find("t") == nullptr);
    ManualClock clock{start};
    LLD_CHECK_THROWS(Show("x", 1, 1, 100, clock, 0s), std::invalid_argument);
}

// ---- 2. Holds --------------------------------------------------------

LLD_TEST(ac_2_1_a_hold_marks_its_seats_held_until_its_expiry) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}, {'B', 4}});
    LLD_CHECK(hold.has_value());
    LLD_CHECK_EQ(hold.value().id.value, std::uint64_t{1});
    LLD_CHECK(hold.value().expires_at == start + 300s);
    LLD_CHECK_EQ(hold.value().amount, Cents{2000});
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::held);
    LLD_CHECK_EQ(world.state({'B', 4}), SeatState::held);
    LLD_CHECK_EQ(world.show().count(SeatState::held), std::size_t{2});
    LLD_CHECK(world.show().invariants_hold());
}

LLD_TEST(ac_2_2_a_held_seat_is_refused_to_everyone_else) {
    World world;
    LLD_CHECK(world.hold({{'A', 1}}).has_value());
    const HoldResult second = world.hold({{'A', 1}});
    LLD_CHECK(!second.has_value());
    LLD_CHECK_EQ(second.error(), HoldError::seat_held);
}

// [snippet:all-or-nothing-test]
LLD_TEST(ac_2_3_a_hold_of_several_seats_is_all_or_nothing) {
    World world;
    const HoldResult taken = world.hold({{'A', 3}});
    // A3 is held, so asking for A1 A2 A3 takes nothing, not just A1 and A2.
    LLD_CHECK_EQ(world.hold({{'A', 1}, {'A', 2}, {'A', 3}}).error(), HoldError::seat_held);
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK_EQ(world.state({'A', 2}), SeatState::available);

    LLD_CHECK(world.confirm("r1", taken.value().id).has_value());
    LLD_CHECK_EQ(world.hold({{'A', 2}, {'A', 3}}).error(), HoldError::seat_booked);
    LLD_CHECK_EQ(world.state({'A', 2}), SeatState::available);
    LLD_CHECK_EQ(world.show().count(SeatState::held), std::size_t{0});
}
// [/snippet:all-or-nothing-test]

LLD_TEST(ac_2_4_a_bad_request_is_refused_with_a_reason_and_changes_nothing) {
    World world;
    LLD_CHECK_EQ(world.service.hold("nope", {{'A', 1}}).error(), HoldError::unknown_show);
    LLD_CHECK_EQ(world.hold({}).error(), HoldError::no_seats);
    LLD_CHECK_EQ(world.hold({{'A', 1}, {'C', 1}}).error(), HoldError::unknown_seat);
    LLD_CHECK_EQ(world.hold({{'@', 1}}).error(), HoldError::unknown_seat);
    LLD_CHECK_EQ(world.hold({{'A', 0}}).error(), HoldError::unknown_seat);
    LLD_CHECK_EQ(world.hold({{'A', 5}}).error(), HoldError::unknown_seat);
    LLD_CHECK_EQ(world.hold({{'A', 1}, {'A', 2}, {'A', 1}}).error(), HoldError::duplicate_seat);
    LLD_CHECK_EQ(world.show().count(SeatState::available), std::size_t{8});
}

LLD_TEST(ac_2_5_release_frees_the_seats_once) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}, {'A', 2}});
    LLD_CHECK(world.service.release("s", hold.value().id));
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK_EQ(world.state({'A', 2}), SeatState::available);
    LLD_CHECK(!world.service.release("s", hold.value().id));
    LLD_CHECK(!world.service.release("s", HoldId{99}));
    LLD_CHECK(!world.service.release("nope", hold.value().id));
    LLD_CHECK(world.hold({{'A', 1}}).has_value());
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id).error(), ConfirmError::hold_released);
}

// ---- 3. Expiry -------------------------------------------------------

// [snippet:expiry-tests]
LLD_TEST(ac_3_1_a_hold_expires_exactly_at_its_expiry_time) {
    World world;
    LLD_CHECK(world.hold({{'A', 1}}).has_value());
    world.clock.advance(299s);
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::held);
    LLD_CHECK_EQ(world.hold({{'A', 1}}).error(), HoldError::seat_held);
    world.clock.advance(1s);  // now == expires_at: the hold is over
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK(world.hold({{'A', 1}}).has_value());
    LLD_CHECK(world.show().invariants_hold());
}

LLD_TEST(ac_3_2_confirm_after_expiry_is_refused_and_charges_nothing) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    world.clock.advance(300s);
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id).error(), ConfirmError::hold_expired);
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id).error(), ConfirmError::hold_expired);
    LLD_CHECK_EQ(world.confirm("r2", hold.value().id).error(), ConfirmError::hold_expired);
    LLD_CHECK(world.payments.charges().empty());
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
}

LLD_TEST(ac_3_3_confirm_one_second_before_expiry_books) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    world.clock.advance(299s);
    LLD_CHECK(world.confirm("r1", hold.value().id).has_value());
    world.clock.advance(1h);  // a booking does not expire
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::booked);
}
// [/snippet:expiry-tests]

LLD_TEST(ac_3_4_an_expired_hold_cannot_be_released_or_revived) {
    World world;
    const HoldResult first = world.hold({{'A', 1}});
    world.clock.advance(300s);
    const HoldResult second = world.hold({{'A', 1}});
    LLD_CHECK(second.has_value());
    // Releasing the old hold must not free the seat the new hold owns.
    LLD_CHECK(!world.service.release("s", first.value().id));
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::held);
    LLD_CHECK(world.confirm("r2", second.value().id).has_value());
    LLD_CHECK(world.show().invariants_hold());
}

// ---- 4. Confirmation and idempotency ---------------------------------

LLD_TEST(ac_4_1_confirm_charges_the_hold_amount_and_books_its_seats) {
    World world;
    const HoldResult hold = world.hold({{'B', 2}, {'B', 3}});
    const ConfirmResult result = world.confirm("r1", hold.value().id);
    LLD_CHECK(result.has_value());
    const Booking& booking = result.value();
    LLD_CHECK_EQ(booking.number, std::uint64_t{1});
    LLD_CHECK_EQ(booking.show, std::string("s"));
    LLD_CHECK(booking.hold == hold.value().id);
    LLD_CHECK(booking.seats == hold.value().seats);
    LLD_CHECK_EQ(booking.amount, Cents{2000});
    LLD_CHECK_EQ(booking.payment_reference, std::string("pay-1"));
    const auto charges = world.payments.charges();
    LLD_CHECK_EQ(charges.size(), std::size_t{1});
    LLD_CHECK_EQ(charges.at(0).key, std::string("r1"));
    LLD_CHECK_EQ(charges.at(0).amount, Cents{2000});
    LLD_CHECK_EQ(charges.at(0).card, card);
    LLD_CHECK_EQ(world.state({'B', 2}), SeatState::booked);
    LLD_CHECK_EQ(world.state({'B', 3}), SeatState::booked);
    LLD_CHECK(!world.service.release("s", hold.value().id));  // a booking is not a hold
    LLD_CHECK(world.show().invariants_hold());
}

// [snippet:idempotency-tests]
LLD_TEST(ac_4_2_the_same_request_id_gets_the_same_result_and_pays_once) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    const ConfirmResult first = world.confirm("r1", hold.value().id);
    world.clock.advance(1h);  // long after the hold would have expired
    const ConfirmResult again = world.confirm("r1", hold.value().id);
    LLD_CHECK(first.has_value());
    LLD_CHECK(again == first);
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}

LLD_TEST(ac_4_3_a_request_id_reused_for_another_hold_is_refused) {
    World world;
    const HoldResult one = world.hold({{'A', 1}});
    const HoldResult two = world.hold({{'A', 2}});
    LLD_CHECK(world.confirm("r1", one.value().id).has_value());
    LLD_CHECK_EQ(world.confirm("r1", two.value().id).error(), ConfirmError::request_reused);
    LLD_CHECK_EQ(world.state({'A', 2}), SeatState::held);
    // The stored answer for r1 is untouched.
    LLD_CHECK(world.confirm("r1", one.value().id).has_value());
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}

LLD_TEST(ac_4_4_a_second_request_id_for_a_confirmed_hold_is_refused) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    LLD_CHECK(world.confirm("r1", hold.value().id).has_value());
    LLD_CHECK_EQ(world.confirm("r2", hold.value().id).error(), ConfirmError::already_confirmed);
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}

LLD_TEST(ac_4_5_a_refusal_is_repeated_too) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id, bad_card).error(),
                 ConfirmError::payment_declined);
    // Same id, now with a good card: still the first answer, no new charge.
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id, card).error(),
                 ConfirmError::payment_declined);
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}
// [/snippet:idempotency-tests]

LLD_TEST(ac_4_6_an_unknown_hold_or_show_is_refused) {
    World world;
    LLD_CHECK_EQ(world.confirm("r1", HoldId{42}).error(), ConfirmError::unknown_hold);
    LLD_CHECK_EQ(world.service.confirm("r2", "nope", HoldId{1}, card).error(),
                 ConfirmError::unknown_show);
    LLD_CHECK(world.payments.charges().empty());
}

// ---- 5. Payment ------------------------------------------------------

LLD_TEST(ac_5_1_a_declined_payment_releases_the_hold) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}, {'A', 2}});
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id, bad_card).error(),
                 ConfirmError::payment_declined);
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK_EQ(world.state({'A', 2}), SeatState::available);
    LLD_CHECK(!world.service.release("s", hold.value().id));
    LLD_CHECK_EQ(world.confirm("r2", hold.value().id).error(), ConfirmError::hold_released);
    LLD_CHECK(world.payments.refunds().empty());
    LLD_CHECK(world.show().invariants_hold());
}

// [snippet:race-tests]
// The race that dropping the lock opens, played out in one thread: the
// gateway's hook runs while the payment is "in flight" with no lock held.
LLD_TEST(ac_5_2_a_hold_that_expires_during_payment_is_refunded_not_booked) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    HoldResult other = HoldError::no_seats;  // replaced inside the hook
    world.payments.during_charge([&] {
        world.clock.advance(300s);         // the hold runs out...
        other = world.hold({{'A', 1}});    // ...and another customer takes the seat
    });
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id).error(),
                 ConfirmError::hold_lost_during_payment);
    LLD_CHECK(other.has_value());
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::held);  // still the other customer's
    LLD_CHECK_EQ(world.show().count(SeatState::booked), std::size_t{0});
    const auto refunds = world.payments.refunds();
    LLD_CHECK_EQ(refunds.size(), std::size_t{1});
    LLD_CHECK_EQ(refunds.at(0), std::string("pay-1"));
    LLD_CHECK(world.show().invariants_hold());
    // The other customer can still confirm the seat.
    world.payments.during_charge(nullptr);
    LLD_CHECK(world.confirm("r2", other.value().id).has_value());
}

LLD_TEST(ac_5_3_a_hold_released_during_payment_is_refunded_not_booked) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    world.payments.during_charge([&] { LLD_CHECK(world.service.release("s", hold.value().id)); });
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id).error(),
                 ConfirmError::hold_lost_during_payment);
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK_EQ(world.payments.refunds().size(), std::size_t{1});
}

LLD_TEST(ac_5_4_a_second_request_id_during_payment_is_refused_not_charged) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    ConfirmResult during = ConfirmError::unknown_hold;  // replaced inside the hook
    bool first_call = true;
    world.payments.during_charge([&] {
        if (!first_call) return;
        first_call = false;
        during = world.confirm("r2", hold.value().id);
    });
    LLD_CHECK(world.confirm("r1", hold.value().id).has_value());
    LLD_CHECK_EQ(during.error(), ConfirmError::payment_in_progress);
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
    // payment_in_progress was not stored, so r2 now gets the current answer.
    LLD_CHECK_EQ(world.confirm("r2", hold.value().id).error(), ConfirmError::already_confirmed);
}
// [/snippet:race-tests]

// [snippet:payment-failure-tests]
LLD_TEST(ac_5_5_a_decline_after_the_hold_expired_during_payment_refunds_nothing) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    world.payments.during_charge([&] { world.clock.advance(300s); });
    LLD_CHECK_EQ(world.confirm("r1", hold.value().id, bad_card).error(),
                 ConfirmError::payment_declined);
    LLD_CHECK(world.payments.refunds().empty());
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::available);
    LLD_CHECK(world.show().invariants_hold());
}

LLD_TEST(ac_5_6_a_gateway_that_throws_leaves_the_hold_for_a_retry) {
    World world;
    const HoldResult hold = world.hold({{'A', 1}});
    bool fail = true;
    world.payments.during_charge([&] {
        if (fail) {
            fail = false;
            throw std::runtime_error("network down");
        }
    });
    LLD_CHECK_THROWS(world.confirm("r1", hold.value().id), std::runtime_error);
    LLD_CHECK_EQ(world.state({'A', 1}), SeatState::held);
    LLD_CHECK(world.payments.charges().empty());
    // The same request id starts again rather than waiting for ever.
    LLD_CHECK(world.confirm("r1", hold.value().id).has_value());
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}
// [/snippet:payment-failure-tests]

// ---- 6. Real threads (label: concurrency) ----------------------------

// [snippet:thread-tests]
// [snippet:lock-thread-tests]
// Sixteen threads wait at a latch, so they all try to hold seat A1 at the
// same moment. Exactly one may win, every round.
LLD_TEST(ac_6_1_many_threads_holding_one_seat_exactly_one_wins) {
    constexpr int threads = 16;
    for (int round = 0; round < 50; ++round) {
        World world;
        std::vector<HoldResult> results(threads, HoldError::no_seats);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                // Each thread writes only its own element of results, so the
                // writes do not race; the join below publishes them.
                pool.emplace_back([&world, &results, &start_together, t] {
                    start_together.arrive_and_wait();
                    results[static_cast<std::size_t>(t)] = world.hold({{'A', 1}});
                });
            }
        }  // jthreads join here
        int winners = 0;
        for (const HoldResult& result : results) {
            if (result.has_value()) {
                ++winners;
            } else {
                LLD_CHECK_EQ(result.error(), HoldError::seat_held);
            }
        }
        LLD_CHECK_EQ(winners, 1);
        LLD_CHECK(world.show().invariants_hold());
    }
}

// Overlapping pairs: A1A2, A2A3, A3A4, A4A1 and so on, all at once. However
// the threads interleave, no seat may end up in two holds.
LLD_TEST(ac_6_2_overlapping_multi_seat_holds_never_share_a_seat) {
    constexpr int threads = 8;
    for (int round = 0; round < 50; ++round) {
        World world;
        std::vector<HoldResult> results(threads, HoldError::no_seats);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                pool.emplace_back([&world, &results, &start_together, t] {
                    const char row = t < 4 ? 'A' : 'B';
                    const std::vector<SeatId> pair{{row, t % 4 + 1}, {row, (t + 1) % 4 + 1}};
                    start_together.arrive_and_wait();
                    results[static_cast<std::size_t>(t)] = world.hold(pair);
                });
            }
        }
        std::set<SeatId> taken;
        std::size_t held = 0;
        for (const HoldResult& result : results) {
            if (!result.has_value()) continue;
            for (const SeatId seat : result.value().seats) {
                LLD_CHECK(taken.insert(seat).second);  // never a seat twice
                ++held;
            }
        }
        LLD_CHECK_EQ(world.show().count(SeatState::held), held);
        LLD_CHECK(held >= 4);  // at least one pair wins in each row
        LLD_CHECK(world.show().invariants_hold());
    }
}

// [/snippet:lock-thread-tests]

// [snippet:confirm-thread-tests]
// Eight threads confirm with the same request id (a client retrying while
// the first try is still running). One charge, and every thread gets the
// same booking: the later ones wait in begin_confirm for the first, or
// read its stored answer if they arrive after it is decided.
LLD_TEST(ac_6_3_concurrent_repeats_of_one_request_pay_once_and_agree) {
    constexpr int threads = 8;
    for (int round = 0; round < 30; ++round) {
        World world;
        const HoldId hold = world.hold({{'A', 1}}).value().id;
        std::vector<ConfirmResult> results(threads, ConfirmError::unknown_hold);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                pool.emplace_back([&world, &results, &start_together, hold, t] {
                    start_together.arrive_and_wait();
                    results[static_cast<std::size_t>(t)] = world.confirm("same", hold);
                });
            }
        }
        LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
        for (const ConfirmResult& result : results) {
            LLD_CHECK(result.has_value());
            LLD_CHECK(result == results.front());
        }
    }
}

// Eight threads confirm one hold with eight different request ids. Exactly
// one booking and one charge; the others are told why not.
LLD_TEST(ac_6_4_concurrent_confirms_of_one_hold_book_it_once) {
    constexpr int threads = 8;
    for (int round = 0; round < 30; ++round) {
        World world;
        const HoldId hold = world.hold({{'A', 1}, {'A', 2}}).value().id;
        std::vector<ConfirmResult> results(threads, ConfirmError::unknown_hold);
        {
            std::latch start_together(threads);
            std::vector<std::jthread> pool;
            for (int t = 0; t < threads; ++t) {
                pool.emplace_back([&world, &results, &start_together, hold, t] {
                    start_together.arrive_and_wait();
                    results[static_cast<std::size_t>(t)] =
                        world.confirm("r" + std::to_string(t), hold);
                });
            }
        }
        int booked = 0;
        for (const ConfirmResult& result : results) {
            if (result.has_value()) {
                ++booked;
            } else {
                LLD_CHECK(result.error() == ConfirmError::already_confirmed ||
                          result.error() == ConfirmError::payment_in_progress);
            }
        }
        LLD_CHECK_EQ(booked, 1);
        LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
        LLD_CHECK_EQ(world.show().count(SeatState::booked), std::size_t{2});
    }
}

// The show's lock must be free while the gateway works. Inside the charge,
// another thread asks for a seat's state, which needs the lock. If the lock
// were held, that thread could not finish and wait_for would time out. The
// future lives outside the hook, so even then the test does not deadlock:
// the thread finishes once confirm drops the lock.
LLD_TEST(ac_6_5_the_lock_is_not_held_while_the_gateway_is_called) {
    World world;
    const HoldId hold = world.hold({{'A', 1}}).value().id;
    std::future<std::optional<SeatState>> probe;
    bool answered = false;
    world.payments.during_charge([&] {
        probe = std::async(std::launch::async, [&world] {
            return world.service.state_of("s", {'A', 2});
        });
        answered = probe.wait_for(10s) == std::future_status::ready;
    });
    LLD_CHECK(world.confirm("r1", hold).has_value());
    LLD_CHECK(answered);
    LLD_CHECK(probe.get() == SeatState::available);
}

// A repeat of a request, on another thread, started while the first try's
// payment is in flight. The hook then keeps the payment in flight for
// 200 ms and checks that the repeat has not answered: its answer cannot
// exist yet, so it must be waiting in begin_confirm. A repeat that did not
// wait (that said payment_in_progress, say) would answer well within that
// time. If the machine is so busy that the repeat has not even reached the
// show by then, it reads the stored answer later and the test still
// passes, without having exercised the wait; it can never fail falsely.
LLD_TEST(ac_6_6_a_repeat_during_payment_waits_for_the_first_answer) {
    World world;
    const HoldId hold = world.hold({{'A', 1}}).value().id;
    std::future<ConfirmResult> repeat;
    bool answered_early = true;
    bool first_call = true;
    world.payments.during_charge([&] {
        if (!first_call) return;
        first_call = false;
        repeat = std::async(std::launch::async,
                            [&world, hold] { return world.confirm("r1", hold); });
        answered_early = repeat.wait_for(200ms) == std::future_status::ready;
    });
    const ConfirmResult first = world.confirm("r1", hold);
    LLD_CHECK(first.has_value());
    LLD_CHECK(!answered_early);
    LLD_CHECK(repeat.get() == first);  // woken by the first answer, and the same
    LLD_CHECK_EQ(world.payments.charges().size(), std::size_t{1});
}

// [/snippet:confirm-thread-tests]

// [snippet:random-thread-test]
// Eight customers, each doing 300 random holds, confirms (some with a
// declined card), and releases, while another thread moves the clock on so
// holds can expire mid-flight. The schedule differs on every run; the
// checks are the invariants that must hold for every schedule.
LLD_TEST(ac_6_7_random_customers_never_double_book_and_money_matches) {
    World world(3, 5);
    constexpr int customers = 8;
    std::vector<std::vector<Booking>> bookings(customers);
    {
        std::latch start_together(customers + 1);
        std::vector<std::jthread> pool;
        for (int c = 0; c < customers; ++c) {
            pool.emplace_back([&world, &bookings, &start_together, c] {
                std::mt19937 random(static_cast<std::mt19937::result_type>(c + 1));
                std::uniform_int_distribution<int> row(0, 2), number(1, 5), size(1, 3), act(0, 3);
                start_together.arrive_and_wait();
                for (int step = 0; step < 300; ++step) {
                    std::vector<SeatId> seats;
                    const int wanted = size(random);
                    for (int i = 0; i < wanted; ++i) {
                        seats.push_back({static_cast<char>('A' + row(random)), number(random)});
                    }
                    const HoldResult hold = world.hold(seats);
                    if (!hold.has_value()) continue;
                    const int choice = act(random);
                    if (choice == 0) {
                        static_cast<void>(world.service.release("s", hold.value().id));
                    } else if (choice <= 2) {
                        const std::string request = std::to_string(c) + "-" + std::to_string(step);
                        const ConfirmResult result = world.confirm(
                            request, hold.value().id, choice == 1 ? card : bad_card);
                        if (result.has_value()) {
                            bookings[static_cast<std::size_t>(c)].push_back(result.value());
                        }
                    }  // choice 3: walk away and let the hold expire
                }
            });
        }
        pool.emplace_back([&world, &start_together] {
            start_together.arrive_and_wait();
            for (int tick = 0; tick < 200; ++tick) world.clock.advance(60s);
        });
    }
    std::set<SeatId> sold;
    Cents booked_amount = 0;
    std::size_t booked_seats = 0;
    for (const auto& list : bookings) {
        for (const Booking& booking : list) {
            booked_amount += booking.amount;
            for (const SeatId seat : booking.seats) {
                LLD_CHECK(sold.insert(seat).second);  // the invariant: never sold twice
                ++booked_seats;
            }
        }
    }
    LLD_CHECK_EQ(world.show().count(SeatState::booked), booked_seats);
    // Money kept = approved charges minus refunds = what the bookings cost.
    std::map<std::string, Cents> approved;
    std::size_t index = 0;
    for (const auto& charge : world.payments.charges()) {
        ++index;  // the fake numbers references by position: pay-1, pay-2, ...
        if (charge.card == card) approved["pay-" + std::to_string(index)] = charge.amount;
    }
    for (const std::string& refund : world.payments.refunds()) approved.erase(refund);
    Cents kept = 0;
    for (const auto& entry : approved) kept += entry.second;
    LLD_CHECK_EQ(kept, booked_amount);
    LLD_CHECK(world.show().invariants_hold());
}
// [/snippet:random-thread-test]
// [/snippet:thread-tests]
