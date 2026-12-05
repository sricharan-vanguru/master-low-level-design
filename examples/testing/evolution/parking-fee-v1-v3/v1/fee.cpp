#include "v1/fee.hpp"

#include <algorithm>
#include <stdexcept>

namespace v1 {

using namespace std::chrono_literals;

// [snippet:rates]
// Private to this file (unnamed namespace), as before. The grace period is
// the same for every vehicle; the rates are not.
namespace {
constexpr auto grace = 15min;

// The two prices that depend on the vehicle, kept together.
struct Rates {
    Cents per_hour;
    Cents day_cap;
};

// The rates for one kind of vehicle. Each `return {300, 1'800};` builds a
// Rates from the braces: per_hour first, then day_cap. Motorcycles pay half
// the car prices and vans one and a half times.
Rates rates_for(Vehicle vehicle) {
    switch (vehicle) {
    case Vehicle::car:
        return {300, 1'800};
    case Vehicle::motorcycle:
        return {150, 900};
    case Vehicle::van:
        return {450, 2'700};
    }
    // Reached only if `vehicle` holds none of the three names, which a
    // cast from a stray int could do. Every case above returns, so this
    // line also tells the compiler that the function never falls off its
    // end without a value.
    throw std::invalid_argument("unknown vehicle");
}
}  // namespace

Cents parking_fee(const Stay& stay) {
    if (stay.exit < stay.entry) {
        throw std::invalid_argument("exit is before entry");
    }
    const auto stayed = stay.exit - stay.entry;
    if (stayed <= grace) {
        return 0;
    }
    // The only new line in the body: look up this vehicle's rates once,
    // then use them where start used its two constants.
    const Rates rates = rates_for(stay.vehicle);
    const auto whole_days = stayed / 24h;
    const auto started_hours = (stayed % 24h + 59min) / 1h;
    return whole_days * rates.day_cap + std::min(started_hours * rates.per_hour, rates.day_cap);
}
// [/snippet:rates]

}  // namespace v1
