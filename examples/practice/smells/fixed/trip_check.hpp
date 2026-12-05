#pragma once

// PRC-06, snippet 5 reworked: each object answers questions about its own
// data, and the dispatcher asks the driver one question.
// Ownership: a Driver owns its Vehicle, which owns its Insurance, by value.
// Thread safety: none needed; everything is const after construction.

#include <compare>

namespace prc_smell_fixed {

// [snippet:fixed]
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
    // Valid on its last day, and covering paying passengers.
    [[nodiscard]] bool covers_trip_on(Date day) const {
        return covers_passengers_ && day <= expires_;
    }

private:
    Date expires_;
    bool covers_passengers_;
};

class Vehicle {
public:
    Vehicle(int seats, Insurance insurance) : seats_(seats), insurance_(insurance) {}
    [[nodiscard]] bool can_carry(int passengers, Date day) const {
        return passengers <= seats_ && insurance_.covers_trip_on(day);
    }

private:
    int seats_;
    Insurance insurance_;
};

class Driver {
public:
    Driver(Vehicle vehicle, bool suspended) : vehicle_(vehicle), suspended_(suspended) {}
    [[nodiscard]] bool may_take(int passengers, Date day) const {
        return !suspended_ && vehicle_.can_carry(passengers, day);
    }

private:
    Vehicle vehicle_;
    bool suspended_;
};

// The dispatcher now knows only drivers.
inline bool may_take(const Driver& driver, Date today, int passengers) {
    return driver.may_take(passengers, today);
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
