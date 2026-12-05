#pragma once

// The first version, before any of the three changes. The barrier at the
// exit and the mobile app both call parking_fee; neither is released with
// this code, so this header is the interface to protect.

#include <chrono>
#include <cstdint>

namespace start {

// [snippet:interface]
// Money in whole cents, as a 64-bit whole number: 300 means 3.00.
using Cents = std::int64_t;

// A time on the car park's own clock, to the minute. Daylight saving is
// not handled: callers give times on a clock that never jumps.
// std::chrono::local_time is a point in time on a local clock that is not
// tied to any time zone; <std::chrono::minutes> says it counts whole
// minutes. Subtracting two Times gives a std::chrono::minutes duration.

using Time = std::chrono::local_time<std::chrono::minutes>;

// One visit: when the car came in and when it left. A plain struct with
// public members, so a caller can write Stay{entry, exit}.
struct Stay {
    Time entry;
    Time exit;
};

// The fee for one stay. Throws std::invalid_argument if exit is before entry.
Cents parking_fee(const Stay& stay);
// [/snippet:interface]

}  // namespace start
