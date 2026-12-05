// The final design: a car park with two floors and two chargers, a floor
// closed for cleaning, and a receipt with charging on its own line.
#include "fees.hpp"
#include "parking_lot.hpp"
#include "payments.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

using namespace parking;
using namespace std::chrono_literals;

namespace {

// Stands in for the card provider and approves every card.
class DemoPayments final : public Payments {
public:
    bool charge(const std::string& /*card_token*/, std::int64_t /*cents*/) override {
        return true;
    }
};

Time at(std::chrono::minutes since_midnight) { return Time{since_midnight}; }

std::string clock(Time t) {
    const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(t.time_since_epoch());
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << minutes.count() / 60 % 24 << ':'
        << std::setw(2) << minutes.count() % 60;
    return out.str();
}

std::string money(std::int64_t cents) {
    std::ostringstream out;
    out << cents / 100 << '.' << std::setfill('0') << std::setw(2) << cents % 100;
    return out.str();
}

const char* name(VehicleKind kind) {
    switch (kind) {
        case VehicleKind::motorcycle:
            return "motorcycle";
        case VehicleKind::car:
            return "car";
        case VehicleKind::van:
            return "van";
    }
    return "?";
}

void enter(ParkingLot& lot, VehicleKind kind, Time now, Charging charging) {
    std::cout << clock(now) << ' ' << name(kind)
              << (charging == Charging::wanted ? " (wants to charge)" : "") << " enters: ";
    if (const std::optional<Admission> a = lot.enter(kind, now, charging)) {
        std::cout << "ticket " << a->ticket.value << ", floor " << a->floor << ", spot "
                  << a->spot.value << (a->charging ? ", charging" : "") << '\n';
    } else {
        std::cout << "no spot it fits\n";
    }
}

void board(const ParkingLot& lot) {
    for (const int floor : {0, 1}) {
        std::cout << "  floor " << floor << " board: regular "
                  << lot.free_spots(floor, SpotSize::regular) << ", large "
                  << lot.free_spots(floor, SpotSize::large) << '\n';
    }
    std::cout << "  entrance board: regular " << lot.free_spots(SpotSize::regular) << ", large "
              << lot.free_spots(SpotSize::large) << '\n';
}

void pay_and_leave(ParkingLot& lot, int ticket, Time now) {
    const Fee fee = *lot.fee(TicketId{ticket}, now);
    std::cout << clock(now) << " ticket " << ticket << ": parking " << money(fee.parking_cents);
    if (fee.charging_cents > 0) std::cout << ", charging " << money(fee.charging_cents);
    const PayResult paid = lot.pay(TicketId{ticket}, "card", now);
    std::cout << "; paid " << money(paid.charged_cents);
    const ExitResult left = lot.exit(TicketId{ticket}, now + 5min);
    std::cout << (left.status == ExitStatus::opened ? "; gate opens\n" : "; gate stays shut\n");
}

}  // namespace

// [snippet:demo]
int main() {
    DemoPayments payments;  // outlives the lot: declared first
    ParkingLot lot(
        {
            {0, SpotSize::regular},        // spot 1
            {0, SpotSize::regular, true},  // spot 2, charger
            {1, SpotSize::regular},        // spot 3
            {1, SpotSize::regular, true},  // spot 4, charger
            {1, SpotSize::large},          // spot 5
        },
        std::make_shared<HourlyRule>(
            Prices{.motorcycle_cents = 100, .car_cents = 250, .van_cents = 400}),
        payments);
    lot.set_charging_price(150);

    enter(lot, VehicleKind::car, at(8h), Charging::wanted);
    enter(lot, VehicleKind::car, at(8h + 5min), Charging::not_needed);
    enter(lot, VehicleKind::car, at(8h + 10min), Charging::not_needed);
    enter(lot, VehicleKind::car, at(8h + 15min), Charging::not_needed);
    enter(lot, VehicleKind::van, at(8h + 20min), Charging::not_needed);

    std::cout << "09:00 floor 1 closed for cleaning\n";
    lot.close_floor(1);
    pay_and_leave(lot, 2, at(9h));
    board(lot);
    enter(lot, VehicleKind::car, at(9h + 10min), Charging::wanted);

    pay_and_leave(lot, 1, at(10h + 30min));
    pay_and_leave(lot, 4, at(10h + 35min));  // parked on the closed floor
    board(lot);
}
// [/snippet:demo]
