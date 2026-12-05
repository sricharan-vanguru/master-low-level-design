// Step 2 demo: group bookings. One show and a few customers, one after
// another, so the output is the same on every run. The tests with real
// threads are in tests/test_step2.cpp.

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

std::string group_name(GroupRequest group) {
    return std::to_string(group.size) + (group.adjacent ? " together" : " anywhere");
}

}  // namespace

// [snippet:demo]
int main() {
    ManualClock clock{sys_days{2026y / 12 / 5} + 19h};
    FakePaymentGateway payments;
    payments.decline(bad_card);
    BookingService service{clock, payments, 5min};
    service.add_show("matinee", 3, 6, 2000);
    Show& show = *service.find("matinee");
    const auto group = [&](GroupRequest request) {
        const HoldResult result = service.hold_group("matinee", request);
        report("group of " + group_name(request), result);
        return result;
    };

    report("alice holds A3", service.hold("matinee", {{'A', 3}}));
    const HoldResult four = group({4, true});
    const HoldResult three = group({3, true});
    static_cast<void>(group({7, true}));  // printed; not used later
    const HoldResult five = group({5, false});
    static_cast<void>(group({0, false}));  // printed; not used later
    std::cout << "seats (. available, h held, X booked):\n";
    print_map(show);

    report("the group of four confirms (g4-1)",
           service.confirm("g4-1", "matinee", four.value().id, good_card));
    report("its app retries (g4-1)",
           service.confirm("g4-1", "matinee", four.value().id, good_card));
    std::cout << "charges so far: " << payments.charges().size() << "\n";

    std::cout << "the group of five releases its hold: "
              << (service.release("matinee", five.value().id) ? "released" : "nothing to release")
              << "\n";
    clock.advance(5min);
    std::cout << "five minutes pass\n";
    report("the group of three confirms (g3-1)",
           service.confirm("g3-1", "matinee", three.value().id, good_card));
    print_map(show);

    const HoldResult six = group({6, true});
    report("the group of six pays with a declined card (g6-1)",
           service.confirm("g6-1", "matinee", six.value().id, bad_card));
    static_cast<void>(group({15, false}));  // printed; not used later
    print_map(show);
    std::cout << "charges: " << payments.charges().size()
              << ", refunds: " << payments.refunds().size() << "\n";
    std::cout << "invariants hold: " << (show.invariants_hold() ? "yes" : "no") << "\n";
}
// [/snippet:demo]
