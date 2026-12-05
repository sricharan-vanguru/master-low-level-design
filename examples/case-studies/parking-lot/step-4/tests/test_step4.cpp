// Step 4, change 2: spots with electric chargers (FR-10, FR-11).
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
    bool charge(const std::string& card_token, std::int64_t cents) override {
        if (card_token == "declined") return false;
        charges.push_back(cents);
        return true;
    }
    std::vector<std::int64_t> charges;
};

Time at(std::chrono::seconds since_midnight) { return Time{since_midnight}; }

std::shared_ptr<const FeeRule> hourly() {
    return std::make_shared<HourlyRule>(
        Prices{.motorcycle_cents = 100, .car_cents = 250, .van_cents = 400});
}

const std::vector<SpotPlan> plan{
    {0, SpotSize::regular},        // spot 1
    {0, SpotSize::regular, true},  // spot 2, charger
    {1, SpotSize::regular, true},  // spot 3, charger
    {0, SpotSize::large},          // spot 4
    {1, SpotSize::large, true},    // spot 5, charger
};

}  // namespace

// [snippet:charging-tests]
// The `plan` here, defined earlier in this file: spot 1 regular (floor 0),
// spot 2 regular with charger (floor 0), spot 3 regular with charger
// (floor 1), spot 4 large (floor 0), spot 5 large with charger (floor 1).
// Every car enters at 08:00 into an empty lot with the hourly rule.

// AC-1.5: two drivers who want to charge get the two regular charger spots,
// ground floor first, even though ordinary spot 1 is free.
LLD_TEST(ac_1_5_a_driver_who_wants_to_charge_gets_a_charger_spot) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const Admission a = *lot.enter(VehicleKind::car, at(8h), Charging::wanted);
    LLD_CHECK(a.spot == SpotId{2} && a.charging);
    // The next one goes upstairs rather than to an ordinary spot.
    const Admission b = *lot.enter(VehicleKind::car, at(8h), Charging::wanted);
    LLD_CHECK(b.spot == SpotId{3} && b.charging);
}

// AC-1.6: a car that does not charge gets ordinary spot 1. The next one
// gets charger spot 2 rather than large spot 4 (size before charger), and
// is not billed for charging.
LLD_TEST(ac_1_6_other_drivers_get_ordinary_spots_first_but_are_not_turned_away) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    LLD_CHECK(lot.enter(VehicleKind::car, at(8h))->spot == SpotId{1});
    // No ordinary regular spot is left: a charger spot of the right size
    // comes before a large spot, and the car does not charge.
    const Admission b = *lot.enter(VehicleKind::car, at(8h));
    LLD_CHECK(b.spot == SpotId{2} && !b.charging);
}

// AC-1.7: with floor 1 closed, spot 2 is the only charger spot open. The
// second driver who wants to charge falls through to pass 2 and gets
// ordinary spot 1, with charging false.
LLD_TEST(ac_1_7_no_charger_free_means_an_ordinary_spot_and_no_charging) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.close_floor(1);
    lot.enter(VehicleKind::car, at(8h), Charging::wanted);  // spot 2
    const Admission b = *lot.enter(VehicleKind::car, at(8h), Charging::wanted);
    LLD_CHECK(b.spot == SpotId{1} && !b.charging);
}

// AC-2.7: 08:00 to 10:30 is 3 started hours, so parking is 3 x 250 = 750
// and charging 3 x 150 = 450. The charging car owes and is charged 1'200;
// the car beside it, which did not ask to charge, owes only 750.
LLD_TEST(ac_2_7_charging_is_billed_per_started_hour_and_shown_separately) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.set_charging_price(150);
    const TicketId ev = lot.enter(VehicleKind::car, at(8h), Charging::wanted)->ticket;
    const TicketId plain = lot.enter(VehicleKind::car, at(8h))->ticket;
    const std::optional<Fee> fee = lot.fee(ev, at(10h + 30min));
    LLD_CHECK(fee && fee->parking_cents == 750 && fee->charging_cents == 450);
    LLD_CHECK(lot.amount_due(ev, at(10h + 30min)) == 1'200);
    LLD_CHECK(lot.amount_due(plain, at(10h + 30min)) == 750);
    LLD_CHECK(lot.pay(ev, "card", at(10h + 30min)).charged_cents == 1'200);
}

// AC-4.3: as with the fee rule, the price in force at entry is used: it is
// copied into the ticket, so changing it later affects later entries only. One hour at
// 150, one hour at 200. A negative price is refused with an exception.
LLD_TEST(ac_4_3_the_charging_price_is_the_one_shown_at_entry) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.set_charging_price(150);
    const TicketId before = lot.enter(VehicleKind::car, at(8h), Charging::wanted)->ticket;
    lot.set_charging_price(200);
    const TicketId after = lot.enter(VehicleKind::car, at(8h), Charging::wanted)->ticket;
    LLD_CHECK(lot.fee(before, at(9h))->charging_cents == 150);
    LLD_CHECK(lot.fee(after, at(9h))->charging_cents == 200);
    LLD_CHECK_THROWS(lot.set_charging_price(-1), std::invalid_argument);
}
// [/snippet:charging-tests]

LLD_TEST(a_van_can_still_use_a_large_charger_spot) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    LLD_CHECK(lot.enter(VehicleKind::van, at(8h))->spot == SpotId{4});
    const Admission b = *lot.enter(VehicleKind::van, at(8h));
    LLD_CHECK(b.spot == SpotId{5} && !b.charging);
    LLD_CHECK(!lot.enter(VehicleKind::van, at(8h)).has_value());
}

LLD_TEST(a_late_exit_includes_the_extra_charging_hour) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    lot.set_charging_price(150);
    const TicketId ev = lot.enter(VehicleKind::car, at(8h), Charging::wanted)->ticket;
    lot.pay(ev, "card", at(8h + 50min));  // 250 + 150
    const ExitResult r = lot.exit(ev, at(9h + 6min));
    LLD_CHECK(r.status == ExitStatus::payment_needed && r.due_cents == 400);
    LLD_CHECK(payments.charges == std::vector<std::int64_t>{400});
}

LLD_TEST(plans_without_chargers_behave_as_in_step_3) {
    FakePayments payments;
    ParkingLot lot({{0, SpotSize::regular}, {0, SpotSize::large}}, hourly(), payments);
    const Admission a = *lot.enter(VehicleKind::car, at(8h), Charging::wanted);
    LLD_CHECK(a.spot == SpotId{1} && !a.charging);
    LLD_CHECK(lot.amount_due(a.ticket, at(9h)) == 250);
    LLD_CHECK(!lot.fee(TicketId{5}, at(9h)).has_value());
}
