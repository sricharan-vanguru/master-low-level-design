#include "booking_service.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace tickets {

void BookingService::add_show(const ShowId& id, int rows, int seats_per_row,
                              Cents price_per_seat) {
    if (shows_.contains(id)) throw std::invalid_argument("show " + id + " already exists");
    shows_.emplace(id, std::make_unique<Show>(id, rows, seats_per_row, price_per_seat, clock_,
                                              hold_for_));
}

Show* BookingService::find(const ShowId& show) const {
    const auto found = shows_.find(show);
    return found == shows_.end() ? nullptr : found->second.get();
}

HoldResult BookingService::hold(const ShowId& show, const std::vector<SeatId>& seats) {
    Show* target = find(show);
    if (target == nullptr) return HoldError::unknown_show;
    return target->hold(seats);
}

HoldResult BookingService::hold_group(const ShowId& show, GroupRequest group) {
    Show* target = find(show);
    if (target == nullptr) return HoldError::unknown_show;
    return target->hold_group(group);
}

bool BookingService::release(const ShowId& show, HoldId hold_id) {
    Show* target = find(show);
    return target != nullptr && target->release(hold_id);
}

// [snippet:confirm]
// Three steps, and the show's lock is held only in the first and the last:
//   1. begin_confirm (locked): answer a repeat, or refuse, or claim the hold.
//   2. charge (no lock): the slow network call. Holding the lock here would
//      make every customer of this show wait for one customer's bank.
//   3. finish_confirm (locked): re-check the hold, then book or give back.
// Dropping the lock in step 2 opens a race: while the money is being taken
// the hold can expire and its seats be held, or even booked, by someone
// else. Step 3 closes it by booking only if the hold is still `paying`; if
// not, the charge is refunded and nothing is booked.
ConfirmResult BookingService::confirm(const RequestId& request, const ShowId& show,
                                      HoldId hold_id, const std::string& card) {
    Show* target = find(show);
    if (target == nullptr) return ConfirmError::unknown_show;

    auto begun = target->begin_confirm(request, hold_id);
    // get_if gives a pointer to the ConfirmResult if that is what begin
    // returned (a repeat or a refusal), and nullptr if it returned PaymentDue.
    if (const auto* answer = std::get_if<ConfirmResult>(&begun)) return *answer;
    const Cents amount = std::get<Show::PaymentDue>(begun).amount;

    PaymentResult paid;
    try {
        paid = payments_.charge(request, amount, card);
    } catch (...) {
        // Without this, the request would stay "in flight" forever and any
        // repeat of it would wait in begin_confirm for good.
        target->abandon_confirm(request, hold_id);
        throw;
    }

    // Structured binding: names the two members of Show::Finished.
    auto [result, refund] = target->finish_confirm(request, hold_id, paid);
    // Also outside the lock. If refund threw, the customer would be owed
    // money with no record of it; a real service would first save the owed
    // refund durably and retry it until it succeeds.
    if (refund) payments_.refund(paid.reference);
    return result;
}
// [/snippet:confirm]

std::optional<SeatState> BookingService::state_of(const ShowId& show, SeatId seat) const {
    Show* target = find(show);
    if (target == nullptr) return std::nullopt;
    return target->state_of(seat);
}

}  // namespace tickets
