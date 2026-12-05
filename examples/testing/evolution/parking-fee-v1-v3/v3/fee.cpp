#include "v3/fee.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace v3 {

using namespace std::chrono_literals;

// [snippet:tariff-check]
// The constructor first stores the four values (the list after the colon),
// then checks them. If a check fails it throws, and no Tariff is made at
// all, so code that holds a Tariff never meets an invalid one.
// std::move(bands) hands the parameter's elements to bands_ without copying.
Tariff::Tariff(std::chrono::minutes grace, std::chrono::minutes step, std::vector<Band> bands,
               Cents day_cap)
    : grace_(grace), step_(step), bands_(std::move(bands)), day_cap_(day_cap) {
    if (grace_ < 0min || step_ <= 0min || day_cap_ < 0) {
        throw std::invalid_argument("negative grace or cap, or a step that is not positive");
    }
    // Checked first, so bands_.front() is only read when there is a band.
    if (bands_.empty() || bands_.front().from != 0min) {
        throw std::invalid_argument("the first band must start at midnight");
    }
    // Each band: a price that is not negative, a start before the next
    // midnight, and (from the second band on) a start later than the one
    // before. `i > 0 &&` comes first so bands_[i - 1] is never read for i 0.
    for (std::size_t i = 0; i < bands_.size(); ++i) {
        if (bands_[i].per_step < 0 || bands_[i].from >= 24h ||
            (i > 0 && bands_[i].from <= bands_[i - 1].from)) {
            throw std::invalid_argument("bands must be in increasing order within one day");
        }
    }
}

// Finds the band a step starts in, and returns that band's car price.
Cents Tariff::price_at(Time step_start) const {
    // floor<days> rounds the time down to the midnight before it, so the
    // difference is the time of day, in minutes after midnight.
    const auto time_of_day = step_start - std::chrono::floor<std::chrono::days>(step_start);
    // The last band that starts at or before this time; the first starts at
    // midnight, so there always is one.
    // std::upper_bound searches the sorted bands (binary search) for the
    // first band that starts AFTER time_of_day. The lambda is the test it
    // uses: "does this time come before this band's start?". `after` is an
    // iterator to that band, or bands_.end() if no band starts later.
    const auto after = std::upper_bound(
        bands_.begin(), bands_.end(), time_of_day,
        [](std::chrono::minutes time, const Band& band) { return time < band.from; });
    // std::prev steps back one band: the last one starting at or before the
    // time. It is safe because `after` is never the first band: that one
    // starts at midnight, which is never after time_of_day.
    // Example, station at 18:59: the first band after it starts at 19:00, so
    // the one before, from 07:00, gives 150. At 19:29 no band starts later,
    // `after` is end(), and the one before it, from 19:00, gives 50.
    return std::prev(after)->per_step;
}
// [/snippet:tariff-check]

// [snippet:fee]
namespace {
// What each vehicle pays, as a percentage of the car price.
Cents percent_of_car_price(Vehicle vehicle) {
    switch (vehicle) {
    case Vehicle::car:
        return 100;
    case Vehicle::motorcycle:
        return 50;
    case Vehicle::van:
        return 150;
    }
    throw std::invalid_argument("unknown vehicle");
}
}  // namespace

// The fee for one stay at one car park. The loop is change 2's, with the
// step, the prices, and the grace period read from the tariff: bill each
// started step at the price of the band it starts in, add the steps of
// each calendar day, cap each day, and add up the days.
Cents parking_fee(const Stay& stay, const Tariff& tariff) {
    if (stay.exit < stay.entry) {
        throw std::invalid_argument("exit is before entry");
    }
    if (stay.exit - stay.entry <= tariff.grace()) {
        return 0;
    }
    // Rounds down to a whole cent; every price in both tariffs divides exactly.
    const Cents percent = percent_of_car_price(stay.vehicle);
    // Multiply first, then divide, so nothing is lost before the division.
    // A van at the city centre: 1,800 * 150 / 100 is 2,700.
    const Cents day_cap = tariff.day_cap() * percent / 100;
    Cents total = 0;  // the capped cost of every finished day
    Cents today = 0;  // the uncapped cost so far of the day being filled
    // The midnight that starts the entry's calendar day.
    auto day = std::chrono::floor<std::chrono::days>(stay.entry);
    // `step` is the start of each billed step, while it is before the exit.
    for (Time step = stay.entry; step < stay.exit; step += tariff.step()) {
        // A step on a new calendar day: close the old day, capped, and
        // start the new one from zero.
        if (std::chrono::floor<std::chrono::days>(step) != day) {
            total += std::min(today, day_cap);
            today = 0;
            day = std::chrono::floor<std::chrono::days>(step);
        }
        // This step's car price, scaled for the vehicle, rounded down.
        today += tariff.price_at(step) * percent / 100;
    }
    // The last day is still open: cap it and add it.
    return total + std::min(today, day_cap);
}
// [/snippet:fee]

// [snippet:tariffs]
// Each tariff is a `static` local: built the first time the function is
// called (safely, even if two threads call it at once), and then kept
// until the program ends. That is why returning a reference to it is safe:
// the object stays alive while the program runs, after the call returns.
const Tariff& city_centre() {
    // The old prices as data. The arguments: 15 minutes' grace, one-hour
    // steps, one band {from midnight, 300 a step}, and the day cap.
    // 3.00 for each started hour at any time of day, at most 18.00 a day.
    static const Tariff tariff(15min, 1h, {{0min, 300}}, 1'800);
    return tariff;
}

const Tariff& station() {
    // The arguments: 10 minutes' grace, 30-minute steps, three bands as
    // {start, price a step}, and the day cap.
    // Half hours: 1.50 from 07:00 to 19:00 and 0.50 otherwise, at most 12.00 a day.
    static const Tariff tariff(10min, 30min, {{0min, 50}, {7h, 150}, {19h, 50}}, 1'200);
    return tariff;
}

// The deprecated old signature just forwards to the new one with the
// city centre tariff, so old callers keep getting the old prices.
Cents parking_fee(const Stay& stay) {
    return parking_fee(stay, city_centre());
}
// [/snippet:tariffs]

}  // namespace v3
