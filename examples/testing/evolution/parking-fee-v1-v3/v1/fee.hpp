#pragma once

// Change 1: motorcycles pay half, and vans one and a half times, both per
// hour and for the day cap. The only change to the interface is a new
// member at the end of Stay, with a default.

#include <chrono>
#include <cstdint>

namespace v1 {

using Cents = std::int64_t;

// A time on the car park's own clock, to the minute. Daylight saving is
// not handled: callers give times on a clock that never jumps.

using Time = std::chrono::local_time<std::chrono::minutes>;

// [snippet:stay-vehicle]
// The kinds of vehicle that pay different prices. An enum class: a fixed
// list of names, written Vehicle::car, that does not turn into an int.
enum class Vehicle { car, motorcycle, van };

struct Stay {
    Time entry;
    Time exit;
    // Added in change 1. Callers written before it, which say Stay{entry, exit},
    // still compile and still mean a car, which is all there was.
    // `= Vehicle::car` is a default member initializer: any Stay built
    // without a third value gets a car. Aggregate initialization fills
    // members in the order they are declared, which is why it goes last.
    Vehicle vehicle = Vehicle::car;
};
// [/snippet:stay-vehicle]

// The fee for one stay. Throws std::invalid_argument if exit is before entry.
Cents parking_fee(const Stay& stay);

}  // namespace v1
