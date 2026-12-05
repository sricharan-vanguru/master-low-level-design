#pragma once

// Temporal coupling: a courier that must be given a vehicle before it can
// take an order, and one that cannot exist without a vehicle.

#include <stdexcept>
#include <string>
#include <utility>

namespace temporal_coupling {

enum class Vehicle { bicycle, scooter, car };

// The furthest each vehicle is sent, in metres.
inline int range_metres(Vehicle vehicle) {
    switch (vehicle) {
    case Vehicle::bicycle:
        return 5'000;
    case Vehicle::scooter:
        return 12'000;
    case Vehicle::car:
        return 30'000;
    }
    throw std::invalid_argument("unknown vehicle");
}

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). A courier is built with only a
// name, and the vehicle is given later. Between the two calls the object
// exists in a state that means nothing, and only a comment says so.
class Courier {
public:
    explicit Courier(std::string name) : name_(std::move(name)) {}

    // Must be called before can_take. Nothing but this comment says so:
    // the compiler accepts can_take on a courier that never had this call.
    void set_vehicle(Vehicle vehicle) {
        vehicle_ = vehicle;
        has_vehicle_ = true;
    }

    // True if the distance is within the vehicle's range. Throws
    // std::logic_error if set_vehicle was never called: the order mistake
    // is found only when the program runs, not when it compiles.
    bool can_take(int distance_metres) const {
        if (!has_vehicle_) {
            throw std::logic_error(name_ + " has no vehicle yet");
        }
        return distance_metres <= range_metres(vehicle_);
    }

private:
    std::string name_;
    Vehicle vehicle_ = Vehicle::bicycle;  // meaningless until set_vehicle
    // A second member whose only job is to say whether the first one is
    // real. Every method that uses vehicle_ has to check it first.
    bool has_vehicle_ = false;
};
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// A courier cannot be built without a vehicle: the only constructor asks
// for one, so Courier courier("Sam"); does not compile. There is no
// "no vehicle yet" state, so there is no flag and no check.
class Courier {
public:
    // The name is taken by value and moved into name_, so a temporary
    // string is not copied.
    Courier(std::string name, Vehicle vehicle) : name_(std::move(name)), vehicle_(vehicle) {}

    // A courier changes vehicle; it is never without one.
    void change_vehicle(Vehicle vehicle) { vehicle_ = vehicle; }

    // Always has a vehicle to look at, so it never throws for a missing one.
    bool can_take(int distance_metres) const { return distance_metres <= range_metres(vehicle_); }

private:
    std::string name_;
    Vehicle vehicle_;
};
// [/snippet:fixed]
}  // namespace fixed

}  // namespace temporal_coupling
