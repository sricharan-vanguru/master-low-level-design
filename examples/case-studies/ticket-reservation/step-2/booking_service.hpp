#pragma once

#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "booking.hpp"
#include "clock.hpp"
#include "payment.hpp"
#include "show.hpp"

namespace tickets {

// [snippet:service]
// The front door: finds the show and, for confirm, runs the payment between
// the two locked halves of the show's work.
//
// Ownership: the service owns its shows (each in a std::unique_ptr, since a
// Show holds a mutex and cannot move). It does not own the clock or the
// gateway; they are references and must outlive the service.
//
// Threads: hold, release, confirm, and the queries may be called from any
// number of threads at once. add_show is setup: call it before the service
// is shared, because it changes the map of shows that the other functions
// read without a lock.
class BookingService {
public:
    BookingService(const Clock& clock, PaymentGateway& payments, std::chrono::seconds hold_for)
        : clock_(clock), payments_(payments), hold_for_(hold_for) {}

    // Throws std::invalid_argument for a repeated id or a bad layout (see Show).
    void add_show(const ShowId& id, int rows, int seats_per_row, Cents price_per_seat);

    HoldResult hold(const ShowId& show, const std::vector<SeatId>& seats);
    // Step 2: lets the show choose the seats (see Show::hold_group).
    HoldResult hold_group(const ShowId& show, GroupRequest group);
    // False if the show or hold is unknown, or the hold has already ended
    // (expired, released, or confirmed). A hold being paid for can be released.
    bool release(const ShowId& show, HoldId hold_id);
    // Pays for and books a hold. Safe to repeat with the same request id:
    // the payment is taken at most once, and every call returns the result
    // of the first. card is passed to the gateway. If the gateway throws,
    // the exception propagates, the hold is kept (unless it ran out
    // meanwhile), and the same request id may be retried.
    ConfirmResult confirm(const RequestId& request, const ShowId& show, HoldId hold_id,
                          const std::string& card);

    std::optional<SeatState> state_of(const ShowId& show, SeatId seat) const;
    // For tests and the demo. nullptr if there is no such show.
    [[nodiscard]] Show* find(const ShowId& show) const;

private:
    const Clock& clock_;
    PaymentGateway& payments_;
    const std::chrono::seconds hold_for_;
    std::map<ShowId, std::unique_ptr<Show>> shows_;
};
// [/snippet:service]

}  // namespace tickets
