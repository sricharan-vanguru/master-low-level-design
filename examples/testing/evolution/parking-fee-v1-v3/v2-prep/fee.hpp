#pragma once

// A refactoring before change 2: the same interface and the same prices
// as v1. Only the inside of parking_fee changes, so that change 2 can
// be a small one.

#include <chrono>
#include <cstdint>

namespace v2_prep {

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

// The fee for one stay. Throws std::invalid_argument if exit is before entry.
Cents parking_fee(const Stay& stay);

}  // namespace v2_prep
