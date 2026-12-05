#include "parking_lot.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace parking {

ParkingLot::ParkingLot(const std::vector<SpotSize>& spots, std::shared_ptr<const FeeRule> rule,
                       Payments& payments)
    : rule_(std::move(rule)), payments_(payments) {
    if (!rule_) throw std::invalid_argument("the lot needs a fee rule");
    spots_.reserve(spots.size());
    for (const SpotSize size : spots) {
        spots_.push_back(Spot{size, std::nullopt});
    }
}

// [snippet:choose-spot]
std::optional<SpotId> ParkingLot::choose_spot(VehicleKind vehicle) const {
    for (const SpotSize size : {SpotSize::small, SpotSize::regular, SpotSize::large}) {
        if (!fits(vehicle, size)) continue;
        for (std::size_t i = 0; i < spots_.size(); ++i) {
            if (spots_[i].size == size && !spots_[i].ticket) {
                return SpotId{static_cast<int>(i) + 1};
            }
        }
    }
    return std::nullopt;
}
// [/snippet:choose-spot]

// [snippet:enter]
// UC-1. Chooses a spot, issues the next ticket under the current rule, and
// marks the spot as holding that ticket. Returns the ticket and spot, or
// std::nullopt with nothing changed if no fitting spot is free.
std::optional<Admission> ParkingLot::enter(VehicleKind vehicle, Time now) {
    const std::optional<SpotId> spot = choose_spot(vehicle);
    if (!spot) return std::nullopt;  // AC-1.3: nothing changes
    // Tickets are numbered 1, 2, 3, ... in order, so the next number is one
    // more than the count issued so far. A refused vehicle (above) uses none.
    const TicketId id{static_cast<int>(tickets_.size()) + 1};
    // emplace_back builds the Ticket directly inside the vector from these
    // constructor arguments. rule_ is copied, not moved: the lot keeps its
    // own share, and the ticket gets another one. *spot reads the SpotId
    // out of the optional (safe: the empty case returned above).
    tickets_.emplace_back(id, vehicle, *spot, now, rule_);  // shares the current rule
    // spot->value is the spot's number; spot n lives at index n - 1.
    spots_[static_cast<std::size_t>(spot->value) - 1].ticket = id;
    return Admission{id, *spot};
}
// [/snippet:enter]

std::optional<std::size_t> ParkingLot::index_of(TicketId ticket) const {
    if (ticket.value < 1 || static_cast<std::size_t>(ticket.value) > tickets_.size()) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(ticket.value) - 1;
}

std::optional<std::int64_t> ParkingLot::amount_due(TicketId ticket, Time now) const {
    const std::optional<std::size_t> i = index_of(ticket);
    if (!i) return std::nullopt;
    return tickets_[*i].amount_due(now);
}

// [snippet:pay]
// UC-2. Charges the card for exactly what is due and records it on the
// ticket. Refuses, changing nothing, for an unknown or used ticket, when
// nothing is due, and when the card is declined. Throws
// std::invalid_argument (from the ticket) if now is before the entry.
PayResult ParkingLot::pay(TicketId ticket, const std::string& card_token, Time now) {
    const std::optional<std::size_t> i = index_of(ticket);
    // `return {PayStatus::unknown_ticket};` builds the PayResult in place:
    // the status given, and charged_cents left at its default of 0.
    if (!i) return {PayStatus::unknown_ticket};
    // A reference to the ticket inside the vector, so record_payment below
    // changes the stored ticket and not a copy. *i is the index inside the
    // optional, known to be there after the check above.
    Ticket& t = tickets_[*i];
    if (t.state() == TicketState::exited) return {PayStatus::used};
    if (!t.may_pay(now)) return {PayStatus::nothing_due};

    const std::int64_t due = t.amount_due(now);
    // The only call that leaves the system. It comes after every check and
    // before any change, so a decline (or an exception from the provider)
    // leaves the ticket exactly as it was.
    if (!payments_.charge(card_token, due)) {
        return {PayStatus::declined};  // AC-2.3: nothing changes
    }
    // `due` and `now` are the same values the checks used, so this call
    // cannot throw.
    t.record_payment(due, now);
    return {PayStatus::paid, due};
}
// [/snippet:pay]

// [snippet:exit]
// UC-3. Opens the gate for a ticket with nothing due, closes the ticket,
// and frees its spot. Refuses, changing nothing, for an unknown or used
// ticket and when money is due (the result then says how much). Throws
// std::invalid_argument (from the ticket) if now is before the entry.
ExitResult ParkingLot::exit(TicketId ticket, Time now) {
    const std::optional<std::size_t> i = index_of(ticket);
    if (!i) return {ExitStatus::unknown_ticket};
    Ticket& t = tickets_[*i];  // safe: nothing below adds to tickets_
    if (t.state() == TicketState::exited) return {ExitStatus::used};
    // The gate stays shut and the driver is told what to pay.
    if (!t.may_exit(now)) return {ExitStatus::payment_needed, t.amount_due(now)};

    t.close(now);
    // Find the ticket's spot by number and empty its optional with reset():
    // the spot holds no ticket, so it is free again.
    spots_[static_cast<std::size_t>(t.spot().value) - 1].ticket.reset();  // INV-1
    return {ExitStatus::opened};
}
// [/snippet:exit]

void ParkingLot::set_rule(std::shared_ptr<const FeeRule> rule) {
    if (!rule) throw std::invalid_argument("the lot needs a fee rule");
    rule_ = std::move(rule);  // tickets already issued keep the old rule
}

int ParkingLot::free_spots(SpotSize size) const {
    int count = 0;
    for (const Spot& spot : spots_) {
        if (spot.size == size && !spot.ticket) ++count;
    }
    return count;
}

}  // namespace parking
