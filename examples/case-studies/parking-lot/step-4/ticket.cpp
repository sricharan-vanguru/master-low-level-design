#include "ticket.hpp"

#include <stdexcept>
#include <utility>

namespace parking {

Ticket::Ticket(TicketId id, VehicleKind vehicle, SpotId spot, Time entered,
               std::shared_ptr<const FeeRule> rule, std::int64_t charging_cents_per_hour)
    : id_(id),
      vehicle_(vehicle),
      spot_(spot),
      entered_(entered),
      rule_(std::move(rule)),
      charging_cents_per_hour_(charging_cents_per_hour) {
    if (!rule_) throw std::invalid_argument("a ticket needs a fee rule");
    if (charging_cents_per_hour_ < 0) throw std::invalid_argument("charging price is negative");
}

// [snippet:ticket-fee]
// The fee for the whole stay up to `now`, in its two parts. Ignores what has
// been paid and the exit window; amount_due deals with those. Throws
// std::invalid_argument if now is before entry.
Fee Ticket::fee(Time now) const {
    if (now < entered_) throw std::invalid_argument("time is before entry");
    const std::chrono::seconds stay = now - entered_;
    // The first value fills parking_cents and the second charging_cents, in
    // the order Fee declares them. Parking is the shared rule, as before.
    // Charging uses the same started_hours as the hourly rule (whole stay,
    // minimum one hour) times the price fixed when the ticket was issued;
    // a ticket that does not charge has a price of 0, so its part is 0.
    return Fee{rule_->fee_cents(vehicle_, stay),
               started_hours(stay) * charging_cents_per_hour_};
}
// [/snippet:ticket-fee]

// [snippet:ticket-rules]
std::int64_t Ticket::amount_due(Time now) const {
    if (now < entered_) throw std::invalid_argument("time is before entry");
    if (state_ == TicketState::exited) return 0;
    if (state_ == TicketState::paid && now <= *paid_at_ + exit_window) return 0;
    const std::int64_t due = fee(now).total_cents() - paid_cents_;
    // INV-4. Only a rule that breaks its contract can make this negative.
    if (due < 0) throw std::logic_error("fee rule charged less for a longer stay");
    return due;
}

bool Ticket::may_pay(Time now) const { return amount_due(now) > 0; }

bool Ticket::may_exit(Time now) const {
    return state_ != TicketState::exited && amount_due(now) == 0;
}

void Ticket::record_payment(std::int64_t cents, Time now) {
    if (!may_pay(now) || cents != amount_due(now)) {
        throw std::logic_error("payment does not match what is due");
    }
    paid_cents_ += cents;
    paid_at_ = now;
    state_ = TicketState::paid;
}

void Ticket::close(Time now) {
    if (!may_exit(now)) throw std::logic_error("ticket may not exit now");
    state_ = TicketState::exited;
}
// [/snippet:ticket-rules]

}  // namespace parking
