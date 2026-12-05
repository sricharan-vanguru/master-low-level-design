#include "tickets.hpp"

#include <stdexcept>
#include <utility>

namespace lld::concepts {

Event::Event(std::string title, Hour starts_at, int capacity, std::int64_t price_cents)
    : title_(std::move(title)),
      starts_at_(starts_at),
      capacity_(capacity),
      price_cents_(price_cents) {
    if (capacity_ < 1 || price_cents_ < 0) {
        throw std::invalid_argument("Event: capacity must be positive and price non-negative");
    }
}

// [snippet:event-impl]
// All or nothing: either every seat asked for is taken, or none is.
bool Event::reserve(int count) noexcept {
    // Check first, change second. A count below 1 is refused too, so a
    // negative count cannot be used to "unsell" seats.
    if (count < 1 || count > remaining()) {
        return false;
    }
    sold_ += count;  // safe: count <= remaining(), so sold_ stays <= capacity_
    return true;
}

// The guard keeps sold_ from going below 0 if nothing is sold.
void Event::release_one() noexcept {
    if (sold_ > 0) --sold_;
}
// [/snippet:event-impl]

void BoxOffice::add_event(EventId id, Event event) {
    if (!events_.try_emplace(id, std::move(event)).second) {
        throw std::invalid_argument("BoxOffice::add_event: ID already used");
    }
}

// [snippet:box-office-impl]
// Sells `quantity` tickets for one event at hour `now`, all or none.
// A quantity below 1 is a caller's bug, so it throws; every other refusal is
// an ordinary answer, returned in the Sale.
Sale BoxOffice::sell(EventId event_id, CustomerId customer, int quantity, Hour now) {
    if (quantity < 1) {
        throw std::invalid_argument("BoxOffice::sell: quantity must be at least 1");
    }
    // find returns an iterator to the (ID, Event) entry, or end() if there
    // is none.
    const auto found = events_.find(event_id);
    if (found == events_.end()) {
        // Builds a Sale from the braces: the result, then `{}`, an empty
        // list of tickets.
        return {Sale::Result::no_such_event, {}};
    }
    // found->second is the Event inside the map. `Event&` is a reference to
    // it, not a copy, so reserve() below changes the stored event.
    Event& event = found->second;
    // Sales close when the event starts: at the start hour itself, too late.
    if (now >= event.starts_at()) {
        return {Sale::Result::too_late, {}};
    }
    // The event keeps its own seat count. If reserve refuses, nothing has
    // changed anywhere.
    if (!event.reserve(quantity)) {
        return {Sale::Result::not_enough_seats, {}};
    }
    // The seats are now sold: issue one ticket record per seat.
    Sale sale{Sale::Result::sold, {}};
    for (int i = 0; i < quantity; ++i) {
        // next_ticket_++ hands out the current number, then adds one, so
        // ticket numbers are 1, 2, 3, ... and never reused.
        const TicketNumber number{next_ticket_++};
        // Record which event and which customer this ticket is for.
        tickets_.emplace(number, IssuedTicket{event_id, customer});
        sale.tickets.push_back(number);
    }
    return sale;
}

// Takes a ticket back at hour `now` and refunds the event's full price, if
// the ticket exists and it is at least 24 hours before the start.

Return BoxOffice::take_back(TicketNumber ticket, Hour now) {
    const auto found = tickets_.find(ticket);
    // Never issued, or already returned (a returned ticket is erased below).
    if (found == tickets_.end()) {
        // refund_cents is left out of the braces, so it takes its default, 0.
        return {Return::Result::no_such_ticket};
    }
    // The ticket record holds its event's ID; at() looks the event up. at()
    // would throw std::out_of_range for a missing key, but every ticket was
    // issued for an event in the map, and events are never removed.
    Event& event = events_.at(found->second.event);
    // The deadline is starts_at - 24. `>` (not `>=`) means the deadline hour
    // itself still counts: for a start at hour 100, hour 76 is allowed and
    // hour 77 is too late.
    if (now > event.starts_at() - hours_before_start_to_return) {
        return {Return::Result::too_late};
    }
    event.release_one();
    // Forget the ticket, so it cannot be returned twice. `found` is invalid
    // after this line and is not used again.
    tickets_.erase(found);
    return {Return::Result::refunded, event.price_cents()};
}

// A query (`const`): the event's totals, or std::nullopt if no event has
// this ID.
std::optional<SalesSummary> BoxOffice::summary(EventId event_id) const {
    const auto found = events_.find(event_id);
    if (found == events_.end()) {
        return std::nullopt;
    }
    const Event& event = found->second;
    // Built on demand from the event's count, so it can never be out of date.
    // sold() is an int and price_cents() a std::int64_t, so the product is
    // worked out in 64 bits. A SalesSummary converts to the optional.
    return SalesSummary{event.sold(), event.remaining(), event.sold() * event.price_cents()};
}
// [/snippet:box-office-impl]

}  // namespace lld::concepts
