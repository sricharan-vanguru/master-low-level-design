// A morning at a small car park: two entries and a refusal, a change of
// prices, a declined card, a late exit, and a used ticket.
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

// Stands in for the card provider. Declines the token "declined".
class DemoPayments final : public Payments {
public:
    bool charge(const std::string& card_token, std::int64_t /*cents*/) override {
        return card_token != "declined";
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

const char* name(PayStatus status) {
    switch (status) {
        case PayStatus::paid:
            return "paid";
        case PayStatus::declined:
            return "card declined";
        case PayStatus::nothing_due:
            return "nothing due";
        case PayStatus::used:
            return "ticket already used";
        case PayStatus::unknown_ticket:
            return "unknown ticket";
    }
    return "?";
}

void enter(ParkingLot& lot, VehicleKind kind, Time now) {
    std::cout << clock(now) << ' ' << name(kind) << " enters: ";
    if (const std::optional<Admission> a = lot.enter(kind, now)) {
        std::cout << "ticket " << a->ticket.value << ", spot " << a->spot.value << '\n';
    } else {
        std::cout << "no spot it fits\n";
    }
}

void pay(ParkingLot& lot, int ticket, const std::string& card, Time now) {
    const PayResult r = lot.pay(TicketId{ticket}, card, now);
    std::cout << clock(now) << " ticket " << ticket << " pays: " << name(r.status);
    if (r.status == PayStatus::paid) std::cout << ' ' << money(r.charged_cents);
    std::cout << '\n';
}

void leave(ParkingLot& lot, int ticket, Time now) {
    const ExitResult r = lot.exit(TicketId{ticket}, now);
    std::cout << clock(now) << " ticket " << ticket << " at the exit: ";
    switch (r.status) {
        case ExitStatus::opened:
            std::cout << "gate opens\n";
            break;
        case ExitStatus::payment_needed:
            std::cout << "gate stays shut, " << money(r.due_cents) << " due\n";
            break;
        case ExitStatus::used:
            std::cout << "ticket already used\n";
            break;
        case ExitStatus::unknown_ticket:
            std::cout << "unknown ticket\n";
            break;
    }
}

}  // namespace

// [snippet:demo]
// The calls enter, pay, and leave below are small helpers earlier in this
// file: each calls the ParkingLot function of (nearly) the same name and
// prints one line of the output. at(9h) turns "9 hours after midnight"
// into a Time; 9h + 10min is 09:10 (chrono literals, so the units are
// checked by the compiler). DemoPayments approves every card token except
// "declined".
int main() {
    // Local objects are destroyed in reverse order of declaration, so the
    // lot (declared second) is gone before the payments object it refers to.
    DemoPayments payments;  // outlives the lot: declared first
    // Spots 1-2 small, 3-5 regular, 6 large. std::make_shared<HourlyRule>
    // creates the rule and returns a shared_ptr to it, which converts to the
    // std::shared_ptr<const FeeRule> the lot asks for. The lot is then the
    // rule's only owner, until tickets take shares of it.
    ParkingLot lot({SpotSize::small, SpotSize::small, SpotSize::regular, SpotSize::regular,
                    SpotSize::regular, SpotSize::large},
                   std::make_shared<HourlyRule>(
                       Prices{.motorcycle_cents = 100, .car_cents = 250, .van_cents = 400}),
                   payments);

    // Ticket 1 (car, spot 3) and ticket 2 (van, spot 6). The second van is
    // refused: spot 6 was the only large spot.
    enter(lot, VehicleKind::car, at(9h));
    enter(lot, VehicleKind::van, at(9h + 10min));
    enter(lot, VehicleKind::van, at(9h + 20min));
    std::cout << "board: small " << lot.free_spots(SpotSize::small) << ", regular "
              << lot.free_spots(SpotSize::regular) << ", large "
              << lot.free_spots(SpotSize::large) << '\n';

    // The lot does not track the time of day: the "11:30" is only printed.
    // set_rule replaces the lot's own pointer. Tickets 1 and 2 still hold
    // shares of the hourly rule, so it stays alive and they keep using it.
    std::cout << "11:30 event prices from now on\n";
    lot.set_rule(std::make_shared<FlatRule>(
        Prices{.motorcycle_cents = 300, .car_cents = 800, .van_cents = 1'200}));
    enter(lot, VehicleKind::car, at(11h + 40min));  // ticket 3, flat rule

    pay(lot, 1, "card-a", at(11h + 45min));  // entered under the hourly rule
    leave(lot, 1, at(11h + 50min));
    pay(lot, 2, "declined", at(12h + 5min));  // refused, ticket unchanged
    pay(lot, 2, "card-b", at(12h + 6min));    // 2 h 56 min: 3 hours of 4.00
    leave(lot, 2, at(12h + 30min));  // the 15 minutes ended at 12:21
    // At 12:30 the van has stayed 3 h 20 min (it entered at 09:10), so a
    // fourth hour has started: 4 x 4.00 minus the 12.00 paid is 4.00 due.
    // Paying it at 12:32 opens a new window, so the exit at 12:35 opens.
    pay(lot, 2, "card-b", at(12h + 32min));
    leave(lot, 2, at(12h + 35min));
    pay(lot, 3, "card-c", at(15h));  // flat rule: 8.00 however long
    leave(lot, 3, at(15h + 5min));
    leave(lot, 1, at(15h + 6min));  // ticket 1 left at 11:50: already used
}
// [/snippet:demo]
