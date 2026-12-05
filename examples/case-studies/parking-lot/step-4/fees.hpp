#pragma once

// Step 2: how a stay is priced (FR-5).

#include "spot.hpp"

#include <chrono>
#include <cstdint>

namespace parking {

// One price per vehicle kind, in cents. The members have names, so a
// caller can write {.motorcycle_cents = 100, .car_cents = 250, ...};
// designated initializers must follow declaration order, so a call that
// uses the names cannot put a van's price in the car's place.
struct Prices {
    std::int64_t motorcycle_cents = 0;
    std::int64_t car_cents = 0;
    std::int64_t van_cents = 0;

    std::int64_t for_vehicle(VehicleKind vehicle) const;
};

// Started hours, at least one: 0 and 60 minutes are 1 hour, 60 minutes
// and 1 second are 2. Throws std::invalid_argument for a negative stay.
std::int64_t started_hours(std::chrono::seconds stay);

// [snippet:fee-rule]
// How a car park prices a stay. A rule is immutable once made, so one
// rule object can be shared by every ticket issued under it.
// Contract: the fee never goes down as the stay gets longer. Paying the
// difference after the exit window has closed (FR-6) relies on this.
class FeeRule {
public:
    virtual ~FeeRule() = default;
    virtual std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const = 0;
};

// A price per started hour, by vehicle kind.
class HourlyRule final : public FeeRule {
public:
    // Throws std::invalid_argument if a price is negative.
    explicit HourlyRule(Prices per_started_hour);
    std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const override;

private:
    Prices per_hour_;
};

// One price per stay, however long, by vehicle kind: for event days.
class FlatRule final : public FeeRule {
public:
    // Throws std::invalid_argument if a price is negative.
    explicit FlatRule(Prices per_stay);
    std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const override;

private:
    Prices per_stay_;
};
// [/snippet:fee-rule]

}  // namespace parking
