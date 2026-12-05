#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 5): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/trip_check.hpp.

#include <compare>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// A calendar date. The defaulted <=> compares year, then month, then day.
struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
    friend auto operator<=>(const Date&, const Date&) = default;
};

class Insurance {
public:
    Insurance(Date expires, bool covers_passengers)
        : expires_(expires), covers_passengers_(covers_passengers) {}
    [[nodiscard]] Date expires() const { return expires_; }
    [[nodiscard]] bool covers_passengers() const { return covers_passengers_; }

private:
    Date expires_;
    bool covers_passengers_;
};

class Vehicle {
public:
    Vehicle(int seats, Insurance insurance) : seats_(seats), insurance_(insurance) {}
    [[nodiscard]] int seats() const { return seats_; }
    [[nodiscard]] const Insurance& insurance() const { return insurance_; }

private:
    int seats_;
    Insurance insurance_;  // owned by value
};

class Driver {
public:
    Driver(Vehicle vehicle, bool suspended) : vehicle_(vehicle), suspended_(suspended) {}
    [[nodiscard]] const Vehicle& vehicle() const { return vehicle_; }
    [[nodiscard]] bool suspended() const { return suspended_; }

private:
    Vehicle vehicle_;  // owned by value
    bool suspended_;
};

// In the dispatcher: may this driver take a trip for this many passengers?
inline bool may_take(const Driver& driver, Date today, int passengers) {
    return !driver.suspended() && driver.vehicle().insurance().expires() >= today &&
           driver.vehicle().insurance().covers_passengers() &&
           driver.vehicle().seats() >= passengers;
}
// [/snippet:flawed]

}  // namespace prc_smell_flawed
