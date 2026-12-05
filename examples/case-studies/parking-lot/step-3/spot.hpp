#pragma once

// What can park where. Vehicle kinds and spot sizes are values, not class
// hierarchies: nothing a car does differs from what a van does, except
// the size of spot it needs.

#include <compare>

namespace parking {

enum class VehicleKind { motorcycle, car, van };

// Declared smallest first; allocation relies on this order (FR-2).
enum class SpotSize { small, regular, large };

// [snippet:fits]
// FR-1: a motorcycle fits any spot, a car a regular or large one, and a
// van only a large one.
constexpr bool fits(VehicleKind vehicle, SpotSize spot) {
    switch (vehicle) {
        case VehicleKind::motorcycle:
            return true;
        case VehicleKind::car:
            return spot != SpotSize::small;
        case VehicleKind::van:
            return spot == SpotSize::large;
    }
    return false;  // not reached for a valid VehicleKind
}
// [/snippet:fits]

// The number painted on the spot, from 1.
struct SpotId {
    int value;
    friend auto operator<=>(SpotId, SpotId) = default;
};

}  // namespace parking
