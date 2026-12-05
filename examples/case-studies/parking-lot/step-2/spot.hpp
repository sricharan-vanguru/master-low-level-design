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
// Takes a vehicle kind and a spot size and answers "may this vehicle park
// in a spot of this size?". It never throws. The whole nine-entry table of
// FR-1 is these few lines: one case per vehicle kind, each saying which
// sizes it accepts. constexpr means the compiler can also work the answer
// out while compiling, when both arguments are known then.
constexpr bool fits(VehicleKind vehicle, SpotSize spot) {
    // A switch over an enum class: one `case` per vehicle kind. Each case
    // returns, so there is no `break` and no fall-through to the next one.
    // With no `default`, the compiler can warn if a new kind is added to
    // VehicleKind and is not handled here.
    switch (vehicle) {
        case VehicleKind::motorcycle:
            return true;  // every size
        case VehicleKind::car:
            return spot != SpotSize::small;  // regular or large
        case VehicleKind::van:
            return spot == SpotSize::large;  // large only
    }
    // Every real VehicleKind returned above. A function returning bool must
    // still return something on every path, so this line keeps the compiler
    // happy; only a value cast from an out-of-range int could reach it.
    return false;  // not reached for a valid VehicleKind
}
// [/snippet:fits]

// The number painted on the spot, from 1.
struct SpotId {
    int value;
    friend auto operator<=>(SpotId, SpotId) = default;
};

}  // namespace parking
