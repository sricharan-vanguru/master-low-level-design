#include "dispatch.hpp"

#include <algorithm>
#include <cstdlib>
#include <optional>

namespace lift {

// [snippet:nearest-car]
// Three cases:
//   1. The car has no stops: it comes straight to the call.
//   2. The call is on the car's way: ahead of it (or here with the doors
//      open) and going the same way. The car stops there as it passes.
//   3. Otherwise the car first goes on to its farthest stop ahead (the
//      call's floor counts if it is ahead), turns, and comes back.
// Case 3 is an estimate: it follows the route only as far as the first
// turn, then counts straight from there to the call, which is not always
// the way the car really goes.
// Example: a car at 2 going up with a stop at 8, and a down call at 5:
// case 3, turn at 8, cost (8 - 2) + (8 - 5) = 9.
int nearest_car(const Car& car, HallCall call) noexcept {
    const Floor here = car.floor();
    const int straight = std::abs(call.floor - here);
    if (!car.has_stops()) return straight;

    const Direction way = car.direction();
    const bool ahead = way == Direction::up ? call.floor > here : call.floor < here;
    const bool open_here = call.floor == here && car.state() == CarState::doors_open;
    if ((ahead || open_here) && call.direction == way) return straight;

    Floor turn = car.farthest_stop(way).value_or(here);  // no stop ahead: it turns where it is
    if (ahead) turn = way == Direction::up ? std::max(turn, call.floor) : std::min(turn, call.floor);
    return std::abs(turn - here) + std::abs(turn - call.floor);
}
// [/snippet:nearest-car]

int least_busy(const Car& car, HallCall /*call*/) noexcept {  // the call does not matter here
    return car.pending();
}

}  // namespace lift
