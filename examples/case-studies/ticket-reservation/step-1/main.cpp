// Step 1 demo: one show and a few customers, one after another, so the
// output is the same on every run. The tests with real threads are in
// tests/test_step1.cpp.

#include <chrono>
#include <iostream>
#include <string>
#include <vector>

#include "booking_service.hpp"
#include "payment.hpp"

using namespace tickets;
using namespace std::chrono;

namespace {

const std::string good_card = "4000-0000-0000-0001";
const std::string bad_card = "4000-0000-0000-0002";

std::string money(Cents cents) {
    const Cents part = cents % 100;
    return "$" + std::to_string(cents / 100) + (part < 10 ? ".0" : ".") + std::to_string(part);
}

std::string seat_list(const std::vector<SeatId>& seats) {
    std::string text;
    for (const SeatId seat : seats) text += (text.empty() ? "" : " ") + to_string(seat);
    return text;
}

void report(const std::string& what, const HoldResult& result) {
    std::cout << what << ": ";
    if (result) {
        std::cout << "hold " << result.value().id.value << " on " << seat_list(result.value().seats)
                  << ", " << money(result.value().amount) << "\n";
    } else {
        std::cout << "refused, " << to_string(result.error()) << "\n";
    }
}

void report(const std::string& what, const ConfirmResult& result) {
    std::cout << what << ": ";
    if (result) {
        const Booking& booking = result.value();
        std::cout << "booking " << booking.number << " for " << seat_list(booking.seats) << ", "
                  << money(booking.amount) << ", payment " << booking.payment_reference << "\n";
    } else {
        std::cout << "refused, " << to_string(result.error()) << "\n";
    }
}

// One line per row: . available, h held, X booked.
void print_map(Show& show) {
    for (int row = 0; row < show.rows(); ++row) {
        const char letter = static_cast<char>('A' + row);
        std::cout << "  " << letter << " ";
        for (int number = 1; number <= show.seats_per_row(); ++number) {
            switch (show.state_of({letter, number}).value()) {
                case SeatState::available: std::cout << '.'; break;
                case SeatState::held: std::cout << 'h'; break;
                case SeatState::booked: std::cout << 'X'; break;
            }
        }
        std::cout << "\n";
    }
}

}  // namespace

// [snippet:demo]
int main() {
    ManualClock clock{sys_days{2026y / 12 / 5} + 19h};
    FakePaymentGateway payments;
    payments.decline(bad_card);
    BookingService service{clock, payments, 5min};
    service.add_show("evening", 2, 4, 2500);
    Show& show = *service.find("evening");

    const HoldResult alice = service.hold("evening", {{'A', 1}, {'A', 2}});
    report("alice holds A1 A2", alice);
    report("bob holds A2 A3", service.hold("evening", {{'A', 2}, {'A', 3}}));
    std::cout << "A3 after bob's refusal: " << to_string(show.state_of({'A', 3}).value()) << "\n";

    report("alice confirms (alice-1)",
           service.confirm("alice-1", "evening", alice.value().id, good_card));
    report("alice's app retries (alice-1)",
           service.confirm("alice-1", "evening", alice.value().id, good_card));
    std::cout << "charges so far: " << payments.charges().size() << "\n";

    const HoldResult carol = service.hold("evening", {{'B', 1}});
    report("carol holds B1", carol);
    clock.advance(5min);
    std::cout << "five minutes pass\n";
    report("carol confirms (carol-1)",
           service.confirm("carol-1", "evening", carol.value().id, good_card));

    const HoldResult dan = service.hold("evening", {{'B', 1}, {'B', 2}});
    report("dan holds B1 B2", dan);
    report("dan confirms with a declined card (dan-1)",
           service.confirm("dan-1", "evening", dan.value().id, bad_card));
    std::cout << "B1 after dan: " << to_string(show.state_of({'B', 1}).value()) << "\n";

    // Erin's bank is slow: while their payment is in flight, their hold runs
    // out and frank holds the same seat.
    const HoldResult erin = service.hold("evening", {{'B', 1}});
    report("erin holds B1", erin);
    bool slow = true;  // only erin's charge is slow
    payments.during_charge([&] {
        if (!slow) return;
        slow = false;
        clock.advance(5min);
        std::cout << "  (during erin's payment, five minutes pass)\n";
        report("  frank holds B1", service.hold("evening", {{'B', 1}}));
    });
    report("erin confirms (erin-1)",
           service.confirm("erin-1", "evening", erin.value().id, good_card));
    std::cout << "charges: " << payments.charges().size()
              << ", refunds: " << payments.refunds().size() << "\n";

    std::cout << "seats (. available, h held, X booked):\n";
    print_map(show);
    std::cout << "invariants hold: " << (show.invariants_hold() ? "yes" : "no") << "\n";
}
// [/snippet:demo]
