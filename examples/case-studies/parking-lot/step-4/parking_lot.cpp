#include "parking_lot.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace parking {

ParkingLot::ParkingLot(const std::vector<SpotPlan>& spots, std::shared_ptr<const FeeRule> rule,
                       Payments& payments)
    : rule_(std::move(rule)), payments_(payments) {
    if (!rule_) throw std::invalid_argument("the lot needs a fee rule");
    spots_.reserve(spots.size());
    for (const SpotPlan& spot : spots) {
        spots_.push_back(Spot{spot.floor, spot.size, spot.charger, std::nullopt});
    }
}

// [snippet:choose-spot]
// The free spot of this size and kind on the lowest open floor, lowest
// number first.
// This is the inner loop of step 3's choose_spot, moved into a helper with
// one more filter: the spot must be a charger spot if `charger` is true and
// an ordinary spot if it is false. Returns std::nullopt if none is free.
std::optional<SpotId> ParkingLot::best_spot(SpotSize size, bool charger) const {
    std::optional<std::size_t> best;  // empty until a candidate is found
    for (std::size_t i = 0; i < spots_.size(); ++i) {
        const Spot& spot = spots_[i];
        // Skip the wrong size, the wrong kind of spot, a taken spot, or a
        // spot on a closed floor.
        if (spot.size != size || spot.charger != charger || spot.ticket ||
            closed_floors_.contains(spot.floor)) {
            continue;
        }
        // Strictly lower floor only, so on one floor the lowest number stays.
        if (!best || spot.floor < spots_[*best].floor) best = i;
    }
    if (!best) return std::nullopt;
    return SpotId{static_cast<int>(*best) + 1};
}

// FR-10: a driver who wants to charge gets the smallest charger spot that
// fits, if any is free. Otherwise FR-2 as before, with an ordinary spot
// before a charger spot of the same size, so chargers stay free for those
// who want them but a size never goes to waste.
// Only chooses; enter decides whether the ticket is billed for charging.
std::optional<SpotId> ParkingLot::choose_spot(VehicleKind vehicle, Charging charging) const {
    // The three sizes, smallest first, written once and used by both loops.
    constexpr SpotSize sizes[] = {SpotSize::small, SpotSize::regular, SpotSize::large};
    // Pass 1, only for a driver who wants to charge: charger spots only,
    // smallest fitting size first. A charger spot of any fitting size beats
    // an ordinary spot.
    if (charging == Charging::wanted) {
        for (const SpotSize size : sizes) {
            if (!fits(vehicle, size)) continue;
            // Declare and test in one `if`: return the spot as soon as one
            // is found; otherwise try the next size.
            if (const std::optional<SpotId> spot = best_spot(size, true)) return spot;
        }
    }
    // Pass 2, for everyone else, and for a charging driver when no charger
    // spot was free (AC-1.7): size first, as in step 3, and within each
    // size an ordinary spot (false) before a charger spot (true).
    for (const SpotSize size : sizes) {
        if (!fits(vehicle, size)) continue;
        for (const bool charger : {false, true}) {
            if (const std::optional<SpotId> spot = best_spot(size, charger)) return spot;
        }
    }
    return std::nullopt;
}
// [/snippet:choose-spot]

// [snippet:enter]
std::optional<Admission> ParkingLot::enter(VehicleKind vehicle, Time now, Charging charging) {
    const std::optional<SpotId> spot = choose_spot(vehicle, charging);
    if (!spot) return std::nullopt;  // AC-1.3: nothing changes
    Spot& chosen = spots_[static_cast<std::size_t>(spot->value) - 1];
    const bool charges = charging == Charging::wanted && chosen.charger;
    const TicketId id{static_cast<int>(tickets_.size()) + 1};
    tickets_.emplace_back(id, vehicle, *spot, now, rule_,  // shares the current rule
                          charges ? charging_cents_per_hour_ : 0);
    chosen.ticket = id;
    return Admission{id, *spot, chosen.floor, charges};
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
PayResult ParkingLot::pay(TicketId ticket, const std::string& card_token, Time now) {
    const std::optional<std::size_t> i = index_of(ticket);
    if (!i) return {PayStatus::unknown_ticket};
    Ticket& t = tickets_[*i];
    if (t.state() == TicketState::exited) return {PayStatus::used};
    if (!t.may_pay(now)) return {PayStatus::nothing_due};

    const std::int64_t due = t.amount_due(now);
    if (!payments_.charge(card_token, due)) {
        return {PayStatus::declined};  // AC-2.3: nothing changes
    }
    t.record_payment(due, now);
    return {PayStatus::paid, due};
}
// [/snippet:pay]

// [snippet:exit]
ExitResult ParkingLot::exit(TicketId ticket, Time now) {
    const std::optional<std::size_t> i = index_of(ticket);
    if (!i) return {ExitStatus::unknown_ticket};
    Ticket& t = tickets_[*i];
    if (t.state() == TicketState::exited) return {ExitStatus::used};
    if (!t.may_exit(now)) return {ExitStatus::payment_needed, t.amount_due(now)};

    t.close(now);
    spots_[static_cast<std::size_t>(t.spot().value) - 1].ticket.reset();  // INV-1
    return {ExitStatus::opened};
}
// [/snippet:exit]

std::optional<Fee> ParkingLot::fee(TicketId ticket, Time now) const {
    const std::optional<std::size_t> i = index_of(ticket);
    if (!i) return std::nullopt;
    return tickets_[*i].fee(now);
}

void ParkingLot::set_charging_price(std::int64_t cents_per_started_hour) {
    if (cents_per_started_hour < 0) throw std::invalid_argument("charging price is negative");
    charging_cents_per_hour_ = cents_per_started_hour;
}

void ParkingLot::set_rule(std::shared_ptr<const FeeRule> rule) {
    if (!rule) throw std::invalid_argument("the lot needs a fee rule");
    rule_ = std::move(rule);  // tickets already issued keep the old rule
}

int ParkingLot::free_spots(SpotSize size) const {
    int count = 0;
    for (const Spot& spot : spots_) {
        if (spot.size == size && !spot.ticket && !closed_floors_.contains(spot.floor)) ++count;
    }
    return count;
}

int ParkingLot::free_spots(int floor, SpotSize size) const {
    check_floor(floor);
    int count = 0;
    for (const Spot& spot : spots_) {
        if (spot.floor == floor && spot.size == size && !spot.ticket) ++count;
    }
    return count;
}

void ParkingLot::check_floor(int floor) const {
    for (const Spot& spot : spots_) {
        if (spot.floor == floor) return;
    }
    throw std::invalid_argument("no spots on that floor");
}

void ParkingLot::close_floor(int floor) {
    check_floor(floor);
    closed_floors_.insert(floor);
}

void ParkingLot::open_floor(int floor) {
    check_floor(floor);
    closed_floors_.erase(floor);
}

}  // namespace parking
