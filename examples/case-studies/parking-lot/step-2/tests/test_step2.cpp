// Step 2: tickets, fees, payment, and exit (UC-1 to UC-4).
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

// A stand-in for the card provider: approves every card except
// "declined", and remembers what it charged.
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

std::shared_ptr<const FeeRule> flat() {
    return std::make_shared<FlatRule>(
        Prices{.motorcycle_cents = 300, .car_cents = 800, .van_cents = 1'200});
}

// Spots 1-2 small, 3-4 regular, 5 large.
const std::vector<SpotSize> plan{SpotSize::small, SpotSize::small, SpotSize::regular,
                                 SpotSize::regular, SpotSize::large};

}  // namespace

LLD_TEST(started_hours_rounds_up_with_a_minimum_of_one) {
    LLD_CHECK_EQ(started_hours(0s), 1);
    LLD_CHECK_EQ(started_hours(1s), 1);
    LLD_CHECK_EQ(started_hours(1h), 1);
    LLD_CHECK_EQ(started_hours(1h + 1s), 2);
    LLD_CHECK_EQ(started_hours(25h), 25);
    LLD_CHECK_THROWS(started_hours(-1s), std::invalid_argument);
}

LLD_TEST(rules_reject_negative_prices) {
    LLD_CHECK_THROWS(HourlyRule(Prices{.car_cents = -1}), std::invalid_argument);
    LLD_CHECK_THROWS(FlatRule(Prices{.van_cents = -1}), std::invalid_argument);
}

LLD_TEST(ac_1_1_entry_issues_a_numbered_ticket_for_the_chosen_spot) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const std::optional<Admission> first = lot.enter(VehicleKind::car, at(9h));
    LLD_CHECK(first && first->ticket == TicketId{1} && first->spot == SpotId{3});
    const std::optional<Admission> second = lot.enter(VehicleKind::motorcycle, at(9h));
    LLD_CHECK(second && second->ticket == TicketId{2} && second->spot == SpotId{1});
    LLD_CHECK_EQ(lot.free_spots(SpotSize::regular), 1);
}

LLD_TEST(ac_1_3_a_refused_vehicle_changes_nothing) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    LLD_CHECK(lot.enter(VehicleKind::van, at(9h)).has_value());
    LLD_CHECK(!lot.enter(VehicleKind::van, at(9h)).has_value());
    // No ticket number was used up by the refusal.
    LLD_CHECK(lot.enter(VehicleKind::car, at(9h))->ticket == TicketId{2});
}

// [snippet:fee-tests]
// Helpers defined earlier in this file: FakePayments approves every card
// token except "declined" and records each amount it charged in its
// `charges` vector. hourly() and flat() make the demo's two rules (car
// 250 an hour; car 800 flat, van 1'200 flat). `plan` is spots 1-2 small,
// 3-4 regular, 5 large. at(9h) is 09:00, and at(10h) + 1s is 10:00:01.

// AC-2.1: the hourly rule at its boundaries. Each check asks the lot what
// a ticket would owe at a given moment, without paying.
LLD_TEST(ac_2_1_hourly_rule_charges_each_started_hour_by_vehicle_kind) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    // enter returns an optional Admission. `->ticket` reads the ticket out
    // of it; that would be undefined if the car had been refused, but this
    // lot is empty, so the test knows there is a spot.
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    const TicketId bike = lot.enter(VehicleKind::motorcycle, at(9h))->ticket;
    LLD_CHECK(lot.amount_due(car, at(9h)) == 250);        // a minimum of one hour
    LLD_CHECK(lot.amount_due(car, at(10h)) == 250);       // exactly one hour
    LLD_CHECK(lot.amount_due(car, at(10h) + 1s) == 500);  // a second hour started
    LLD_CHECK(lot.amount_due(bike, at(10h) + 1s) == 200);  // 2 hours x 100
}

// AC-2.2: a flat price for one minute and for fourteen hours alike.
LLD_TEST(ac_2_2_flat_rule_charges_one_price_however_long) {
    FakePayments payments;
    ParkingLot lot(plan, flat(), payments);
    const TicketId van = lot.enter(VehicleKind::van, at(9h))->ticket;
    LLD_CHECK(lot.amount_due(van, at(9h) + 1min) == 1'200);
    LLD_CHECK(lot.amount_due(van, at(23h)) == 1'200);
}
// [/snippet:fee-tests]

LLD_TEST(ac_2_3_a_declined_card_changes_nothing) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    LLD_CHECK(lot.pay(car, "declined", at(9h + 30min)).status == PayStatus::declined);
    LLD_CHECK(payments.charges.empty());
    LLD_CHECK(lot.amount_due(car, at(9h + 30min)) == 250);
    LLD_CHECK(lot.exit(car, at(9h + 31min)).status == ExitStatus::payment_needed);
}

// [snippet:window-tests]
// Four tests of the 15-minute exit window (FR-6, FR-7). Each car enters at
// 09:00 into an empty lot with the hourly rule (2.50 an hour for a car).

// AC-2.4: pays 250 at 09:50, then tries again at 09:55. The second attempt
// is refused as nothing_due, and the fake's record proves the card was
// charged once only.
LLD_TEST(ac_2_4_paying_again_inside_the_window_is_refused_and_not_charged) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    const PayResult first = lot.pay(car, "card", at(9h + 50min));
    LLD_CHECK(first.status == PayStatus::paid && first.charged_cents == 250);
    LLD_CHECK(lot.pay(car, "card", at(9h + 55min)).status == PayStatus::nothing_due);
    LLD_CHECK(payments.charges == std::vector<std::int64_t>{250});
}

// AC-2.5: after the window closes, the ticket owes the fee so far minus
// what it paid, and a second payment adds to the first.
LLD_TEST(ac_2_5_after_the_window_only_the_difference_is_charged) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    // The PayResult is not needed here; the checks below show the effect.
    lot.pay(car, "card", at(9h + 50min));  // 1 hour: 250
    // At 10:06 the window has closed and a second hour has started.
    LLD_CHECK(lot.amount_due(car, at(10h + 6min)) == 250);
    const PayResult second = lot.pay(car, "card", at(10h + 6min));
    LLD_CHECK(second.status == PayStatus::paid && second.charged_cents == 250);
    // The extra brackets are needed: without them, the comma inside the
    // braces would split LLD_CHECK's argument in two.
    LLD_CHECK(payments.charges == (std::vector<std::int64_t>{250, 250}));
    // Both payments count: at 11:30 three hours have started and 500 is paid.
    // (750 - 500 = 250. Had the second payment replaced the first, it would
    // be 500: this check catches `=` written for `+=`.)
    LLD_CHECK(lot.amount_due(car, at(11h + 30min)) == 250);
}

// AC-3.1: the window includes its last second, and the exit frees the
// spot: free regular spots go back to 2, and the next car gets spot 3.
LLD_TEST(ac_3_1_exit_opens_inside_the_window_and_frees_the_spot) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    lot.pay(car, "card", at(9h + 50min));
    // Exactly 15 minutes later, and a second hour has started: the window
    // still covers it.
    LLD_CHECK(lot.exit(car, at(10h + 5min)).status == ExitStatus::opened);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::regular), 2);
    LLD_CHECK(lot.enter(VehicleKind::car, at(10h + 6min))->spot == SpotId{3});
}

// AC-3.3: two cars both exit 16 minutes after paying, one minute after
// their windows close. Only the one whose stay has entered a new hour owes
// more (250 for the second hour).
LLD_TEST(ac_3_3_late_exit_needs_the_difference_only_if_more_is_due) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId early = lot.enter(VehicleKind::car, at(9h))->ticket;
    const TicketId late = lot.enter(VehicleKind::car, at(9h))->ticket;
    lot.pay(early, "card", at(9h + 10min));
    lot.pay(late, "card", at(9h + 50min));
    // 16 minutes after paying, still inside the first hour: nothing more is due.
    LLD_CHECK(lot.exit(early, at(9h + 26min)).status == ExitStatus::opened);
    // 16 minutes after paying, a second hour has started.
    const ExitResult refused = lot.exit(late, at(10h + 6min));
    LLD_CHECK(refused.status == ExitStatus::payment_needed && refused.due_cents == 250);
}
// [/snippet:window-tests]

LLD_TEST(ac_3_2_an_unpaid_ticket_cannot_exit_and_is_told_the_amount) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId van = lot.enter(VehicleKind::van, at(9h))->ticket;
    const ExitResult result = lot.exit(van, at(11h));
    LLD_CHECK(result.status == ExitStatus::payment_needed && result.due_cents == 800);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::large), 0);
}

LLD_TEST(ac_2_6_and_ac_3_4_unknown_and_used_tickets_are_rejected) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    lot.pay(car, "card", at(9h + 5min));
    lot.exit(car, at(9h + 10min));
    LLD_CHECK(lot.exit(car, at(9h + 11min)).status == ExitStatus::used);
    LLD_CHECK(lot.pay(car, "card", at(12h)).status == PayStatus::used);
    LLD_CHECK(lot.exit(TicketId{9}, at(9h)).status == ExitStatus::unknown_ticket);
    LLD_CHECK(lot.pay(TicketId{0}, "card", at(9h)).status == PayStatus::unknown_ticket);
    LLD_CHECK(!lot.amount_due(TicketId{2}, at(9h)).has_value());
    LLD_CHECK(payments.charges == std::vector<std::int64_t>{250});
}

// [snippet:rule-change-test]
// AC-4.1, AC-4.2: two cars enter at the same moment, one before and one
// after set_rule. After an hour they owe different amounts, so each ticket
// is using the rule that was current when it was issued.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws an
// exception of that type; here, setting a null rule is refused.
LLD_TEST(ac_4_1_and_ac_4_2_a_new_rule_applies_only_to_later_entries) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId before = lot.enter(VehicleKind::car, at(9h))->ticket;
    lot.set_rule(flat());
    const TicketId after = lot.enter(VehicleKind::car, at(9h))->ticket;
    LLD_CHECK(lot.amount_due(before, at(10h)) == 250);  // hourly, as shown at entry
    LLD_CHECK(lot.amount_due(after, at(10h)) == 800);   // flat
    LLD_CHECK_THROWS(lot.set_rule(nullptr), std::invalid_argument);
}
// [/snippet:rule-change-test]

LLD_TEST(a_price_of_zero_needs_no_visit_to_the_pay_station) {
    FakePayments payments;
    ParkingLot lot(plan,
                   std::make_shared<HourlyRule>(
                       Prices{.motorcycle_cents = 0, .car_cents = 250, .van_cents = 400}),
                   payments);
    const TicketId bike = lot.enter(VehicleKind::motorcycle, at(9h))->ticket;
    LLD_CHECK(lot.pay(bike, "card", at(10h)).status == PayStatus::nothing_due);
    LLD_CHECK(lot.exit(bike, at(12h)).status == ExitStatus::opened);
    LLD_CHECK(payments.charges.empty());
}

LLD_TEST(times_before_entry_are_rejected) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    const TicketId car = lot.enter(VehicleKind::car, at(9h))->ticket;
    LLD_CHECK_THROWS(lot.amount_due(car, at(8h)), std::invalid_argument);
}

// [snippet:invariant-test]
// INV-1 and INV-2, seen from outside, after a busy morning: the free
// spots and the vehicles still parked add up to the number of spots, and
// no vehicle still parked can leave without paying.
LLD_TEST(inv_spots_and_tickets_agree_after_many_operations) {
    FakePayments payments;
    ParkingLot lot(plan, hourly(), payments);
    // The test's own list of vehicles still inside, oldest first.
    std::vector<TicketId> parked;
    Time now = at(8h);
    for (int round = 0; round < 40; ++round) {
        now += 7min;  // a new arrival every 7 minutes, from 08:07
        // round % 3 is 0, 1, 2, 0, ...; static_cast turns it into the
        // VehicleKind with that position: motorcycle, car, van, motorcycle, ...
        const VehicleKind kind = static_cast<VehicleKind>(round % 3);
        // Declares `a` and tests it in one `if`: the body runs only when the
        // vehicle was admitted, and `a` exists only inside this statement.
        if (const std::optional<Admission> a = lot.enter(kind, now)) parked.push_back(a->ticket);
        // Every fourth round, the vehicle that has been inside longest pays
        // and leaves 5 minutes later, well inside its window.
        if (round % 4 == 3 && !parked.empty()) {
            const TicketId leaving = parked.front();
            LLD_CHECK(lot.pay(leaving, "card", now).status == PayStatus::paid);
            LLD_CHECK(lot.exit(leaving, now + 5min).status == ExitStatus::opened);
            parked.erase(parked.begin());  // remove it from the front of the list
        }
    }
    // INV-1: every spot is either free or holds one parked vehicle.
    const int free = lot.free_spots(SpotSize::small) + lot.free_spots(SpotSize::regular) +
                     lot.free_spots(SpotSize::large);
    LLD_CHECK_EQ(free + static_cast<int>(parked.size()), static_cast<int>(plan.size()));
    // INV-2: none of the vehicles still inside has paid, and every price is
    // above zero, so each one must be held at the gate.
    for (const TicketId t : parked) {
        LLD_CHECK(lot.exit(t, now + 5min).status == ExitStatus::payment_needed);
    }
}
// [/snippet:invariant-test]
