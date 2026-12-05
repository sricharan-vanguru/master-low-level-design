#include "fees.hpp"

#include <stdexcept>

namespace parking {

namespace {
Prices checked(Prices prices) {
    if (prices.motorcycle_cents < 0 || prices.car_cents < 0 || prices.van_cents < 0) {
        throw std::invalid_argument("a price is negative");
    }
    return prices;
}
}  // namespace

std::int64_t Prices::for_vehicle(VehicleKind vehicle) const {
    switch (vehicle) {
        case VehicleKind::motorcycle:
            return motorcycle_cents;
        case VehicleKind::car:
            return car_cents;
        case VehicleKind::van:
            return van_cents;
    }
    return 0;  // not reached for a valid VehicleKind
}

// [snippet:started-hours]
// How many hours a stay has started, counting at least one. Takes the stay
// as a std::chrono::seconds (a number of seconds with its unit in the type)
// and returns a plain count. Throws std::invalid_argument for a negative
// stay, which would mean an exit time before the entry time.
std::int64_t started_hours(std::chrono::seconds stay) {
    // Lets this function write `0s` for "zero seconds" (a chrono literal).
    using namespace std::chrono_literals;
    if (stay < 0s) throw std::invalid_argument("stay is negative");
    // stay.count() is the plain number of seconds. Integer division drops
    // any remainder (it rounds down), so adding 3'599 (one second short of
    // an hour) first makes it round up instead: 3'600 s gives 1, 3'601 s
    // gives 2. The ' marks are digit separators, ignored by the compiler.
    const std::int64_t hours = (stay.count() + 3'599) / 3'600;  // rounds up
    // A stay of 0 seconds gives 0 above, but the rule is "minimum one hour".
    return hours == 0 ? 1 : hours;
}
// [/snippet:started-hours]

HourlyRule::HourlyRule(Prices per_started_hour) : per_hour_(checked(per_started_hour)) {}

// Real stays are hours or days long, so the product cannot overflow.
std::int64_t HourlyRule::fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const {
    return started_hours(stay) * per_hour_.for_vehicle(vehicle);
}

FlatRule::FlatRule(Prices per_stay) : per_stay_(checked(per_stay)) {}

std::int64_t FlatRule::fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const {
    using namespace std::chrono_literals;
    if (stay < 0s) throw std::invalid_argument("stay is negative");
    return per_stay_.for_vehicle(vehicle);
}

}  // namespace parking
