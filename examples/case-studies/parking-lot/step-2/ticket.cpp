#include "ticket.hpp"

#include <stdexcept>
#include <utility>

namespace parking {

Ticket::Ticket(TicketId id, VehicleKind vehicle, SpotId spot, Time entered,
               std::shared_ptr<const FeeRule> rule)
    : id_(id), vehicle_(vehicle), spot_(spot), entered_(entered), rule_(std::move(rule)) {
    if (!rule_) throw std::invalid_argument("a ticket needs a fee rule");
}

// [snippet:ticket-rules]
// The one place the payment rule lives. Each `if` either throws or returns
// early, so the fee is worked out only for a ticket that is active, or
// paid with its window over.
std::int64_t Ticket::amount_due(Time now) const {
    if (now < entered_) throw std::invalid_argument("time is before entry");
    if (state_ == TicketState::exited) return 0;
    // Inside the exit window nothing is due, even if a new hour has begun.
    // `<=` makes the window include its last second: paid at 11:45, still
    // free at exactly 12:00. *paid_at_ reads the time out of the optional;
    // that is safe here because a paid ticket always has one.
    if (state_ == TicketState::paid && now <= *paid_at_ + exit_window) return 0;
    // now - entered_ is the length of the stay, in seconds. `rule_->` calls
    // fee_cents on whichever rule this ticket was issued with (hourly or
    // flat); the virtual call picks the right version. The fee covers the
    // whole stay, so what was already paid is taken off.
    const std::int64_t due = rule_->fee_cents(vehicle_, now - entered_) - paid_cents_;
    // INV-4. Only a rule that breaks its contract can make this negative.
    if (due < 0) throw std::logic_error("fee rule charged less for a longer stay");
    return due;
}

// An exited ticket owes 0, so it can never pay: "not exited" comes free.
bool Ticket::may_pay(Time now) const { return amount_due(now) > 0; }

// Here "not exited" must be checked by itself, because an exited ticket
// also owes 0 and would otherwise be let out a second time.
bool Ticket::may_exit(Time now) const {
    return state_ != TicketState::exited && amount_due(now) == 0;
}

// Check, then change. The payment must be for exactly what is due: no part
// payments, no overpaying. `||` stops at the first true part, so when
// may_pay is false amount_due is not called a second time.
void Ticket::record_payment(std::int64_t cents, Time now) {
    if (!may_pay(now) || cents != amount_due(now)) {
        throw std::logic_error("payment does not match what is due");
    }
    paid_cents_ += cents;  // `+=`, not `=`: a second payment adds to the first
    paid_at_ = now;        // a new window starts from this payment
    state_ = TicketState::paid;
}

// The ticket's last change. Nothing else is cleared: the spot is freed by
// ParkingLot, which owns the spots.
void Ticket::close(Time now) {
    if (!may_exit(now)) throw std::logic_error("ticket may not exit now");
    state_ = TicketState::exited;
}
// [/snippet:ticket-rules]

}  // namespace parking
