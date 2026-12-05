#pragma once

// Change 2: the day cap applies to each calendar day, not to each 24 hours
// from entry. The interface is unchanged, but some stays that cross
// midnight now cost more.

#include <chrono>
#include <cstdint>

namespace v2 {

using Cents = std::int64_t;

// A time on the car park's own clock, to the minute. Daylight saving is
// not handled: callers give times on a clock that never jumps.

using Time = std::chrono::local_time<std::chrono::minutes>;

enum class Vehicle { car, motorcycle, van };

struct Stay {
    Time entry;
    Time exit;
    // Added in change 1. Callers written before it, which say Stay{entry, exit},
    // still compile and still mean a car, which is all there was.
    Vehicle vehicle = Vehicle::car;
};

// The fee for one stay. Started hours after the grace period are billed,
// and no calendar day costs more than the day cap. An hour belongs to the
// day on which it starts, so an hour from 23:30 is billed to the first day.
// Throws std::invalid_argument if exit is before entry.
Cents parking_fee(const Stay& stay);

}  // namespace v2
