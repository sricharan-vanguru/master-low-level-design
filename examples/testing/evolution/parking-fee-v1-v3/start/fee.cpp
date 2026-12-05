#include "start/fee.hpp"

#include <algorithm>
#include <stdexcept>

namespace start {

using namespace std::chrono_literals;

// [snippet:start-fee]
// The prices. An unnamed namespace keeps them private to this file. 15min
// and 24h are std::chrono durations, written with the literals switched on
// by `using namespace std::chrono_literals;` above.
namespace {
constexpr auto grace = 15min;      // a stay this short is free
constexpr Cents per_hour = 300;    // for each started hour
constexpr Cents day_cap = 1'800;   // the most that 24 hours can cost
}  // namespace

// Works the fee out in one go: whole days at the day cap, plus the started
// hours of what is left, at most one day cap.
Cents parking_fee(const Stay& stay) {
    if (stay.exit < stay.entry) {
        throw std::invalid_argument("exit is before entry");
    }
    // Time minus Time is a duration: how long the stay was, in minutes.
    const auto stayed = stay.exit - stay.entry;
    if (stayed <= grace) {
        return 0;
    }
    // A duration divided by a duration is a plain whole number, rounded
    // down: how many full 24 hours fit in the stay.
    const auto whole_days = stayed / 24h;
    // `stayed % 24h` is the part of the stay after the whole days. Adding
    // 59 minutes before dividing by an hour rounds up, so any started hour
    // counts: 1 minute gives 1, 60 minutes gives 1, 61 minutes gives 2.
    const auto started_hours = (stayed % 24h + 59min) / 1h;
    // Example: noon to noon the next day plus 1 minute is 1,441 minutes:
    // 1 whole day (18.00), and 1 started hour (3.00), so 21.00 in all.
    // std::min keeps the last part from costing more than one day.
    return whole_days * day_cap + std::min(started_hours * per_hour, day_cap);
}
// [/snippet:start-fee]

}  // namespace start
