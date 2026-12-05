#pragma once

// Step 1: spots and allocation only. There are no tickets or fees yet;
// park() returns the spot and leave() frees it.

#include "spot.hpp"

#include <optional>
#include <vector>

namespace parking {

// [snippet:lot]
// Owns its spots by value. Not thread-safe: the car park's server handles
// one request at a time (an assumption in the scope).
// The step 1 car park: a row of numbered spots, each one free or taken.
// It answers two questions (where does this vehicle go? how many spots of
// a size are free?) and records arrivals and departures. Nothing else:
// no tickets, money, or clock yet.
class ParkingLot {
public:
    // One entry per spot; spot n is spots[n - 1].
    // The plan is read once and copied into spots_, all spots free. The
    // plan is taken by const reference (no copy of the argument itself).
    // `explicit` stops a bare vector from turning into a ParkingLot by
    // accident. An empty plan is allowed: a car park that admits nobody.
    explicit ParkingLot(const std::vector<SpotSize>& spots);

    // FR-1, FR-2: the smallest free spot the vehicle fits, lowest number
    // first within a size; nothing if no spot fits.
    // std::optional<SpotId> either holds a spot number or is empty
    // (std::nullopt). Empty means "full for this vehicle", an ordinary
    // answer, so it is not an exception. On success the spot is marked taken.
    std::optional<SpotId> park(VehicleKind vehicle);

    // Frees a taken spot. Throws std::invalid_argument for an unknown
    // or free spot.
    void leave(SpotId spot);

    // FR-3: for the board at the entrance.
    int free_spots(SpotSize size) const;

private:
    // One spot as the car park sees it: its size, fixed by the plan, and
    // whether a vehicle is in it. A struct inside the class, because nothing
    // outside ParkingLot needs it.
    struct Spot {
        SpotSize size;
        bool taken = false;  // every spot starts free
    };
    // The spots in plan order: spot number n is spots_[n - 1]. Held by
    // value, so the car park owns them and nothing has to be freed.
    std::vector<Spot> spots_;
};
// [/snippet:lot]

}  // namespace parking
