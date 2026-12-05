// Step 3, change 1: floors (FR-2 changed, FR-8, FR-9). The step 2 tests
// that do not depend on the plan's shape still hold; these check what
// changed.
#include "fees.hpp"
#include "lld_test.hpp"
#include "parking_lot.hpp"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace parking;
using namespace std::chrono_literals;

namespace {

class FakePayments final : public Payments {
public:
    bool charge(const std::string& card_token, std::int64_t /*cents*/) override {
        return card_token != "declined";
    }
};

Time at(std::chrono::seconds since_midnight) { return Time{since_midnight}; }

std::shared_ptr<const FeeRule> hourly() {
    return std::make_shared<HourlyRule>(
        Prices{.motorcycle_cents = 100, .car_cents = 250, .van_cents = 400});
}

// Listed out of floor order on purpose: spot 1 is on floor 1, spot 2 on
// the ground floor, and so on.
const std::vector<SpotPlan> plan{
    {1, SpotSize::regular},  // spot 1
    {0, SpotSize::regular},  // spot 2
    {1, SpotSize::small},    // spot 3
    {0, SpotSize::large},    // spot 4
    {1, SpotSize::large},    // spot 5
};

}  // namespace

// [snippet:floor-tests]
// The `plan` used here is defined earlier in this file, out of floor order
// on purpose: spot 1 regular on floor 1, spot 2 regular on floor 0, spot 3
// small on floor 1, spot 4 large on floor 0, spot 5 large on floor 1.
// FakePayments approves every card token except "declined".

// AC-1.2 (changed): size first, then floor, then number.
LLD_TEST(ac_1_2_changed_size_first_then_lowest_floor_then_lowest_number) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    // Spot 1 is the first regular spot in the list, but spot 2 is on a
    // lower floor, so it wins. `first &&` checks the optional holds an
    // Admission before `->` reads from it; `&&` stops at the first false.
    const std::optional<Admission> first = lot.enter(VehicleKind::car, at(9h));
    LLD_CHECK(first && first->spot == SpotId{2} && first->floor == 0);
    // The ground floor has no regular spot left; a car still prefers a
    // regular spot upstairs to the large one on the ground floor.
    const std::optional<Admission> second = lot.enter(VehicleKind::car, at(9h));
    LLD_CHECK(second && second->spot == SpotId{1} && second->floor == 1);
    // A van fits only large spots: spot 4, ground floor, beats spot 5.
    LLD_CHECK(lot.enter(VehicleKind::van, at(9h))->spot == SpotId{4});
}

// Two regular spots on the same floor: the lower number wins. The test
// above cannot show this (no floor there has two free spots of one size),
// so a deliberate change to the order within a floor went unnoticed until
// this test was added.
LLD_TEST(ac_1_2_changed_on_one_floor_the_lowest_number_wins) {
    FakePayments payments;
    ParkingLot lot({{0, SpotSize::regular}, {0, SpotSize::regular}}, hourly(), payments);
    LLD_CHECK(lot.enter(VehicleKind::car, at(9h))->spot == SpotId{1});
}

// AC-5.1: with the ground floor closed, cars go upstairs, first to regular
// spot 1, then to large spot 5, and a third car is refused although spots
// 2 and 4 are free. The two boards disagree on purpose: the entrance counts
// open floors only, a floor's own board counts its spots even while closed.
// Reopening the floor makes spot 2 available again.
LLD_TEST(ac_5_1_a_closed_floor_gets_no_new_vehicles) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.close_floor(0);
    LLD_CHECK(lot.enter(VehicleKind::car, at(9h))->spot == SpotId{1});
    LLD_CHECK(lot.enter(VehicleKind::car, at(9h))->spot == SpotId{5});
    // has_value() is false for an empty optional: the car was refused.
    LLD_CHECK(!lot.enter(VehicleKind::car, at(9h)).has_value());
    LLD_CHECK_EQ(lot.free_spots(SpotSize::regular), 0);       // entrance: open floors
    LLD_CHECK_EQ(lot.free_spots(0, SpotSize::regular), 1);    // the closed floor's own board
    lot.open_floor(0);
    LLD_CHECK(lot.enter(VehicleKind::car, at(9h))->spot == SpotId{2});
}

// AC-5.2: a car parked on the ground floor before it closes can still pay
// and leave, and its spot shows as free on that floor's board afterwards.
LLD_TEST(ac_5_2_vehicles_on_a_closed_floor_can_still_leave) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    // `*` copies the Admission out of the optional (safe: the lot is empty).
    const Admission a = *lot.enter(VehicleKind::car, at(9h));
    LLD_CHECK_EQ(a.floor, 0);
    lot.close_floor(0);
    LLD_CHECK(lot.pay(a.ticket, "card", at(10h)).status == PayStatus::paid);
    LLD_CHECK(lot.exit(a.ticket, at(10h + 5min)).status == ExitStatus::opened);
    LLD_CHECK_EQ(lot.free_spots(0, SpotSize::regular), 1);
}
// [/snippet:floor-tests]

LLD_TEST(per_floor_counts_and_unknown_floors) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    LLD_CHECK_EQ(lot.free_spots(1, SpotSize::small), 1);
    LLD_CHECK_EQ(lot.free_spots(0, SpotSize::small), 0);
    lot.enter(VehicleKind::motorcycle, at(9h));
    LLD_CHECK_EQ(lot.free_spots(1, SpotSize::small), 0);
    LLD_CHECK_THROWS(lot.free_spots(2, SpotSize::small), std::invalid_argument);
    LLD_CHECK_THROWS(lot.close_floor(-1), std::invalid_argument);
    LLD_CHECK_THROWS(lot.open_floor(7), std::invalid_argument);
}

LLD_TEST(closing_a_floor_twice_and_opening_an_open_floor_are_harmless) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.close_floor(1);
    lot.close_floor(1);
    lot.open_floor(1);
    lot.open_floor(1);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::small), 1);
}

LLD_TEST(the_fee_and_exit_rules_are_unchanged) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    LLD_CHECK(lot.amount_due(car, at(10h) + 1s) == 500);
    lot.pay(car, "card", at(10h + 1min));
    LLD_CHECK(lot.exit(car, at(10h + 16min)).status == ExitStatus::opened);
}
