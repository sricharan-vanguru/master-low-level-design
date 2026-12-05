#pragma once

// Change 3: a second car park, at the station, with its own prices, which
// differ by time of day; more car parks are planned. Prices become data, a
// Tariff, and parking_fee takes the tariff to use. The old signature
// remains, deprecated, and means the city centre car park as it always did.

#include <chrono>
#include <cstdint>
#include <vector>

namespace v3 {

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

// [snippet:tariff]
// A price per step for a car, from a time of day until the next band starts.
// The station's peak band, for example, is {7h, 150}: from 07:00, 1.50 a
// step. A band has no end time; the next band's `from` is its end.
struct Band {
    std::chrono::minutes from;  // after midnight
    Cents per_step;
};

// One car park's prices. A stay no longer than the grace period is free.
// Otherwise each started step is billed at the band in which it starts,
// and no calendar day costs more than the day cap; a step belongs to the
// day on which it starts. Other vehicles pay a
// fixed percentage of the car price, the same in every car park.
//
// A class, not a struct, because its members are private and only the
// constructor can set them, after checking them: so every Tariff that exists
// is valid, and price_at can rely on that.
class Tariff {
public:
    // Throws std::invalid_argument unless the grace period and the prices
    // are not negative, the step is longer than zero, and the bands start
    // at midnight and then in increasing order, all before the next midnight.
    // `bands` is taken by value: the parameter is a vector of its own (a copy
    // of the caller's, or built straight from a brace list), and it is then
    // moved into the Tariff, so no second copy is made.
    Tariff(std::chrono::minutes grace, std::chrono::minutes step, std::vector<Band> bands,
           Cents day_cap);

    std::chrono::minutes grace() const { return grace_; }
    std::chrono::minutes step() const { return step_; }
    Cents day_cap() const { return day_cap_; }
    // The car price of a step that starts at this time: the price of the
    // band whose start is the latest one at or before that time of day.
    Cents price_at(Time step_start) const;

private:
    std::chrono::minutes grace_;
    std::chrono::minutes step_;
    std::vector<Band> bands_;
    Cents day_cap_;
};
// [/snippet:tariff]

// [snippet:interface]
// The prices of the two car parks. Each object lives until the program ends.
// They return a const reference: every caller shares the one object, can
// read it but not change it, and has nothing to free.
const Tariff& city_centre();
const Tariff& station();

// The fee for one stay. Throws std::invalid_argument if exit is before entry.
Cents parking_fee(const Stay& stay, const Tariff& tariff);

// The signature from before change 3, for callers not yet moved. It still
// works, and means the city centre. [[deprecated("...")]] makes the
// compiler warn at every call, quoting the message, so callers find out
// what to change; a build that treats warnings as errors stops instead.
[[deprecated("say which car park: parking_fee(stay, v3::city_centre())")]]
Cents parking_fee(const Stay& stay);
// [/snippet:interface]

}  // namespace v3
