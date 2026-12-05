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
// FeeRule is an interface (an abstract base class): it says what every rule
// can do, and each concrete rule below says how. A ticket holds a pointer
// to "some FeeRule" and never needs to know which one it is; this is the
// Strategy pattern.
class FeeRule {
public:
    // A virtual destructor, because a rule may be destroyed through a
    // pointer to FeeRule. Without `virtual`, deleting an HourlyRule through
    // a FeeRule* would be undefined behaviour. (A std::shared_ptr made from
    // an HourlyRule remembers the real type anyway, but an interface should
    // be safe however it is held.)
    virtual ~FeeRule() = default;
    // The price in cents for a stay of `stay` seconds by this kind of
    // vehicle. `virtual ... = 0` makes it pure virtual: FeeRule has no
    // body for it, so FeeRule itself cannot be created, and every concrete
    // rule must provide one. `const` promises that pricing a stay does not
    // change the rule, which is what lets many tickets share one rule.
    // Both rules below throw std::invalid_argument for a negative stay.
    virtual std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const = 0;
};

// A price per started hour, by vehicle kind.
// `final` means no class may derive from HourlyRule; `public FeeRule` means
// an HourlyRule can be used anywhere a FeeRule is expected.
class HourlyRule final : public FeeRule {
public:
    // Throws std::invalid_argument if a price is negative.
    // `explicit` stops a Prices from silently turning into an HourlyRule
    // where a rule is expected; the caller has to name the rule they want.
    explicit HourlyRule(Prices per_started_hour);
    // started_hours(stay) times the vehicle's hourly price. `override` asks
    // the compiler to check that this really replaces FeeRule::fee_cents
    // (a typo in the parameters would then be an error, not a new function).
    std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const override;

private:
    Prices per_hour_;
};

// One price per stay, however long, by vehicle kind: for event days.
class FlatRule final : public FeeRule {
public:
    // Throws std::invalid_argument if a price is negative.
    explicit FlatRule(Prices per_stay);
    // The vehicle's price, whatever the length of the stay; a stay of zero
    // seconds costs the same as one of ten hours.
    std::int64_t fee_cents(VehicleKind vehicle, std::chrono::seconds stay) const override;

private:
    Prices per_stay_;
};
// [/snippet:fee-rule]

}  // namespace parking
