#include "v2/fee.hpp"

#include <algorithm>
#include <stdexcept>

namespace v2 {

using namespace std::chrono_literals;

namespace {
constexpr auto grace = 15min;

struct Rates {
    Cents per_hour;
    Cents day_cap;
};

Rates rates_for(Vehicle vehicle) {
    switch (vehicle) {
    case Vehicle::car:
        return {300, 1'800};
    case Vehicle::motorcycle:
        return {150, 900};
    case Vehicle::van:
        return {450, 2'700};
    }
    throw std::invalid_argument("unknown vehicle");
}

// [snippet:calendar-day]
// Change 2: a billed hour belongs to the calendar day on which it starts.
std::chrono::days period_of(Time hour_start) {
    return std::chrono::floor<std::chrono::days>(hour_start).time_since_epoch();
}
}  // namespace

Cents parking_fee(const Stay& stay) {
    if (stay.exit < stay.entry) {
        throw std::invalid_argument("exit is before entry");
    }
    if (stay.exit - stay.entry <= grace) {
        return 0;
    }
    const Rates rates = rates_for(stay.vehicle);
    // Bill each started hour in turn, and cap what each period costs.
    // total: the capped cost of every period already finished.
    // this_period: the uncapped cost so far of the period being filled.
    // period: which calendar day that is, as a count of days since the clock's epoch.
    Cents total = 0;
    Cents this_period = 0;
    std::chrono::days period = period_of(stay.entry);
    // `hour` is the start of each billed hour: entry, entry + 1h, and so on,
    // while it is before the exit. A stay of 61 minutes has two: at entry
    // and an hour later. So the loop runs once per started hour.
    for (Time hour = stay.entry; hour < stay.exit; hour += 1h) {
        // This hour starts a new period: close the old one, capped, and
        // start counting the new one from zero.
        if (period_of(hour) != period) {
            total += std::min(this_period, rates.day_cap);
            this_period = 0;
            period = period_of(hour);
        }
        this_period += rates.per_hour;  // bill this hour to its period
    }
    // The last period is still open when the loop ends: cap it and add it.
    return total + std::min(this_period, rates.day_cap);
}
// [/snippet:calendar-day]

}  // namespace v2
