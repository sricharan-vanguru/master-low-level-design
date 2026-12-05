#include "parking_lot.hpp"

#include <cstddef>
#include <stdexcept>

namespace parking {

ParkingLot::ParkingLot(const std::vector<SpotSize>& spots) {
    spots_.reserve(spots.size());
    for (const SpotSize size : spots) {
        spots_.push_back(Spot{size});
    }
}

// [snippet:park]
// Gives the vehicle the smallest size of spot it fits that has a free spot,
// and within that size the lowest-numbered free spot. Marks the spot taken
// and returns its number, or returns std::nullopt (and changes nothing) if
// no fitting spot is free. Never throws.
std::optional<SpotId> ParkingLot::park(VehicleKind vehicle) {
    // The outer loop tries the sizes in order, smallest first. The braces
    // make a short list of the three sizes for the loop to walk through.
    for (const SpotSize size : {SpotSize::small, SpotSize::regular, SpotSize::large}) {
        // `continue` skips the rest of this pass: a car never looks at the
        // small spots at all.
        if (!fits(vehicle, size)) continue;
        // The inner loop walks the spots from the lowest number up.
        // std::size_t is the unsigned type the vector uses for indexes.
        for (std::size_t i = 0; i < spots_.size(); ++i) {
            // A reference, not a copy, so setting `taken` below changes the
            // spot stored in spots_.
            Spot& spot = spots_[i];
            if (spot.size == size && !spot.taken) {
                spot.taken = true;
                // Index i is spot number i + 1. static_cast<int> turns the
                // unsigned index into the int that SpotId holds. Returning
                // here ends both loops at once: the first match wins.
                return SpotId{static_cast<int>(i) + 1};
            }
        }
    }
    // Every fitting size was tried and none had a free spot.
    return std::nullopt;
}
// [/snippet:park]

void ParkingLot::leave(SpotId spot) {
    if (spot.value < 1 || static_cast<std::size_t>(spot.value) > spots_.size()) {
        throw std::invalid_argument("no such spot");
    }
    Spot& s = spots_[static_cast<std::size_t>(spot.value) - 1];
    if (!s.taken) throw std::invalid_argument("spot is already free");
    s.taken = false;
}

int ParkingLot::free_spots(SpotSize size) const {
    int count = 0;
    for (const Spot& spot : spots_) {
        if (spot.size == size && !spot.taken) ++count;
    }
    return count;
}

}  // namespace parking
