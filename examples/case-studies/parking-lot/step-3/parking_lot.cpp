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
        spots_.push_back(Spot{spot.floor, spot.size, std::nullopt});
    }
}

// [snippet:choose-spot]
// FR-2, changed: the smallest size that fits, then the lowest floor,
// then the lowest number, among open floors.
// Only chooses: it changes nothing, which is why it is const. Returns
// std::nullopt if no open floor has a free spot the vehicle fits.
std::optional<SpotId> ParkingLot::choose_spot(VehicleKind vehicle) const {
    // As in step 2, the sizes are tried smallest first, so size still wins
    // over floor: a free regular spot upstairs beats a large one downstairs.
    for (const SpotSize size : {SpotSize::small, SpotSize::regular, SpotSize::large}) {
        if (!fits(vehicle, size)) continue;
        // The index of the best spot of this size seen so far. It starts
        // empty, meaning "none found yet". Spots need not be in floor
        // order, so the first free one is not always the answer: the loop
        // must look at them all before it knows the lowest floor.
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < spots_.size(); ++i) {
            const Spot& spot = spots_[i];
            // Skip a spot of another size, a taken spot (its optional ticket
            // holds a value), or a spot on a closed floor. set::contains is
            // C++20 and answers "is this floor in the set?".
            if (spot.size != size || spot.ticket || closed_floors_.contains(spot.floor)) continue;
            // Keep this spot if it is the first candidate, or on a strictly
            // lower floor than the best so far. `<`, not `<=`: on the same
            // floor the earlier, lower-numbered spot stays the best.
            if (!best || spot.floor < spots_[*best].floor) best = i;
        }
        // Found one of this size: stop here, without trying larger sizes.
        if (best) return SpotId{static_cast<int>(*best) + 1};
    }
    return std::nullopt;
}
// [/snippet:choose-spot]

// [snippet:enter]
std::optional<Admission> ParkingLot::enter(VehicleKind vehicle, Time now) {
    const std::optional<SpotId> spot = choose_spot(vehicle);
    if (!spot) return std::nullopt;  // AC-1.3: nothing changes
    const TicketId id{static_cast<int>(tickets_.size()) + 1};
    tickets_.emplace_back(id, vehicle, *spot, now, rule_);  // shares the current rule
    spots_[static_cast<std::size_t>(spot->value) - 1].ticket = id;
    return Admission{id, *spot, spots_[static_cast<std::size_t>(spot->value) - 1].floor};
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
