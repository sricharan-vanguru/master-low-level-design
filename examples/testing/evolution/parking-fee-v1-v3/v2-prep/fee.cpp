#include "v2-prep/fee.hpp"

#include <algorithm>
#include <stdexcept>

namespace v2_prep {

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

// [snippet:periods]
// Which capped period a billed hour belongs to: here, the number of whole
// 24-hour periods since entry, as before.
std::chrono::days period_of(Time entry, Time hour_start) {
    return std::chrono::days{(hour_start - entry) / 24h};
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
    // period: which period that is; the first hour is in period 0.
    Cents total = 0;
    Cents this_period = 0;
    std::chrono::days period = period_of(stay.entry, stay.entry);
    // `hour` is the start of each billed hour: entry, entry + 1h, and so on,
    // while it is before the exit. A stay of 61 minutes has two: at entry
    // and an hour later. So the loop runs once per started hour.
    for (Time hour = stay.entry; hour < stay.exit; hour += 1h) {
        // This hour starts a new period: close the old one, capped, and
        // start counting the new one from zero.
        if (period_of(stay.entry, hour) != period) {
            total += std::min(this_period, rates.day_cap);
            this_period = 0;
            period = period_of(stay.entry, hour);
        }
        this_period += rates.per_hour;  // bill this hour to its period
    }
    // The last period is still open when the loop ends: cap it and add it.
    return total + std::min(this_period, rates.day_cap);
}
// [/snippet:periods]

}  // namespace v2_prep
