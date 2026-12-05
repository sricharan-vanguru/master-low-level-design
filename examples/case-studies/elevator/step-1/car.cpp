#include "car.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace lift {

// [snippet:transitions]
bool legal_transition(CarState from, CarState to) noexcept {
    switch (from) {
    case CarState::idle:
        return to == CarState::moving_up || to == CarState::moving_down ||
               to == CarState::doors_open;
    case CarState::moving_up:  // two case labels, one body: both moving states
    case CarState::moving_down:
        return to == CarState::doors_open;
    case CarState::doors_open:
        return true;  // close and wait, close and leave either way, or open again
    }
    return false;  // not reached: every state is handled above
}
// [/snippet:transitions]

std::string to_string(CarState state) {
    switch (state) {
    case CarState::idle: return "idle";
    case CarState::moving_up: return "up";
    case CarState::moving_down: return "down";
    case CarState::doors_open: return "open";
    }
    return "?";
}

namespace {

// The moving state that goes with a direction.
CarState moving(Direction direction) noexcept {
    return direction == Direction::up ? CarState::moving_up : CarState::moving_down;
}

// Checks the arguments before any member is built, so a bad car is
// refused before it exists.
int checked_floors(int floors, Floor start, int door_ticks) {
    if (floors < 2) throw std::invalid_argument("a building needs at least two floors");
    if (start < 0 || start >= floors) {
        throw std::invalid_argument("the start floor is not in the building");
    }
    if (door_ticks < 1) throw std::invalid_argument("doors must stay open for at least one tick");
    return floors;
}

}  // namespace

Car::Car(std::string label, int floors, Floor start, int door_ticks)
    : name_(std::move(label)),
      door_ticks_(door_ticks),
      floor_(start),
      // static_cast: vector sizes are std::size_t; checked_floors has
      // already made sure the int is at least 2, so the cast is exact.
      stops_(static_cast<std::size_t>(checked_floors(floors, start, door_ticks))) {}

bool& Car::call_flag(Stops& stops, Direction direction) noexcept {
    return direction == Direction::up ? stops.up : stops.down;
}

bool Car::call_flag(const Stops& stops, Direction direction) noexcept {
    return direction == Direction::up ? stops.up : stops.down;
}

// at() checks the index. A negative floor becomes a huge std::size_t when
// cast, so it is refused with std::out_of_range too.
Car::Stops& Car::stops_at(Floor floor) { return stops_.at(static_cast<std::size_t>(floor)); }

const Car::Stops& Car::stops_at(Floor floor) const {
    return stops_.at(static_cast<std::size_t>(floor));
}

bool Car::has_car_stop(Floor floor) const { return stops_at(floor).car; }

bool Car::has_hall_call(HallCall call) const {
    return call_flag(stops_at(call.floor), call.direction);
}

int Car::pending() const noexcept {
    int count = 0;
    for (const Stops& stops : stops_) {
        count += int{stops.car} + int{stops.up} + int{stops.down};  // a bool counts as 0 or 1
    }
    return count;
}

// Walks from the far end of the building towards the car and returns the
// first floor with anything on it, which is the farthest one.
std::optional<Floor> Car::farthest_stop(Direction direction) const noexcept {
    const auto any = [](const Stops& stops) { return stops.car || stops.up || stops.down; };
    const Floor top = floors() - 1;
    if (direction == Direction::up) {
        for (Floor floor = top; floor > floor_; --floor) {
            if (any(stops_[static_cast<std::size_t>(floor)])) return floor;
        }
    } else {
        for (Floor floor = 0; floor < floor_; ++floor) {
            if (any(stops_[static_cast<std::size_t>(floor)])) return floor;
        }
    }
    return std::nullopt;
}

// The doors are open on this floor already: such a request is served at
// once. A hall call the other way is stored; the car serves it before it
// leaves if nothing is left ahead (see leave_floor), or on its way back.
void Car::add_car_stop(Floor floor) {
    Stops& stops = stops_at(floor);  // may throw: nothing has changed yet
    if (state_ == CarState::doors_open && floor == floor_) return;
    stops.car = true;
}

void Car::add_hall_call(HallCall call) {
    Stops& stops = stops_at(call.floor);
    if (state_ == CarState::doors_open && call.floor == floor_ && call.direction == direction_) {
        return;
    }
    call_flag(stops, call.direction) = true;
}

// [snippet:stop-rule]
// The collective control rule, asked on arrival at a floor: stop for a car
// stop, or for a hall call in the car's direction. A hall call the other
// way makes the car stop only if nothing is left ahead, because this floor
// is then where the car turns round anyway.
bool Car::wants_to_stop_here() const {
    const Stops& here = stops_at(floor_);
    if (here.car || call_flag(here, direction_)) return true;
    return call_flag(here, opposite(direction_)) && !farthest_stop(direction_);
}

// With the doors open: the people inside who wanted this floor get out,
// and the people waiting to go the car's way get in. Only if that call
// was not there and nothing is left ahead does the car turn round here,
// and then it takes the people waiting to go the new way.
void Car::serve_here() {
    Stops& here = stops_at(floor_);
    here.car = false;
    bool& same_way = call_flag(here, direction_);
    if (same_way) {
        same_way = false;  // a call the other way, if any, waits for leave_floor
        return;
    }
    if (!farthest_stop(direction_)) {
        direction_ = opposite(direction_);
        call_flag(here, direction_) = false;
    }
}
// [/snippet:stop-rule]

// Keep going the same way while there is anything ahead; otherwise turn
// round if there is anything behind; otherwise there is nowhere to go.
std::optional<Direction> Car::next_direction() const noexcept {
    if (farthest_stop(direction_)) return direction_;
    if (farthest_stop(opposite(direction_))) return opposite(direction_);
    return std::nullopt;
}

void Car::open_doors() {
    go(CarState::doors_open);
    door_ticks_left_ = door_ticks_;
    serve_here();
}

// The doors close. If someone on this floor is waiting to go the other way
// and nothing is left ahead, the doors open again for them (serve_here
// turns the car round). Otherwise the car sets off, or waits.
void Car::leave_floor() {
    if (wants_to_stop_here()) {
        open_doors();
        return;
    }
    if (const std::optional<Direction> next = next_direction()) {  // `if` with an initialiser
        direction_ = *next;
        go(moving(direction_));  // the move itself happens on the next tick
        return;
    }
    go(CarState::idle);
}

void Car::move_one_floor() {
    floor_ += direction_ == Direction::up ? 1 : -1;
    if (wants_to_stop_here()) open_doors();  // arriving and opening happen in the same tick
}

// [snippet:step]
// One tick. Each state does one thing:
//   doors_open  count down; when the count reaches zero the doors close
//               and the car decides what to do (leave_floor)
//   idle        if anyone is waiting on this floor, open the doors;
//               else if there are stops elsewhere, set off and move a floor
//   moving_*    move one floor, and open the doors if this floor is a stop
// The car moves only in the last two cases, when its doors are closed.
void Car::step() {
    switch (state_) {
    case CarState::doors_open:
        --door_ticks_left_;
        if (door_ticks_left_ > 0) return;  // still open for this tick
        leave_floor();
        return;
    case CarState::idle: {
        if (!has_stops()) return;
        const Stops& here = stops_at(floor_);
        if (here.car || here.up || here.down) {
            // An idle car has no trip to keep to, so it answers the people
            // on its own floor first, turning to face their call if needed.
            if (!here.car && !call_flag(here, direction_)) direction_ = opposite(direction_);
            open_doors();
            return;
        }
        // There are stops, none of them here, so next_direction has a
        // value; value() would throw std::bad_optional_access if not.
        direction_ = next_direction().value();
        go(moving(direction_));
        move_one_floor();
        return;
    }
    case CarState::moving_up:
    case CarState::moving_down:
        move_one_floor();
        return;
    }
}
// [/snippet:step]

// [snippet:go]
// Every change of state goes through here, so an illegal one is caught at
// the moment it happens. The check comes first: if it throws, the car is
// still in its old state.
void Car::go(CarState next) {
    if (!legal_transition(state_, next)) {
        throw std::logic_error("illegal transition " + to_string(state_) + " -> " + to_string(next));
    }
    state_ = next;
}
// [/snippet:go]

std::string describe(const Car& car) {
    std::string text =
        car.name() + " " + std::to_string(car.floor()) + " " + to_string(car.state()) + " [";
    bool first = true;
    const auto add = [&](const std::string& item) {  // [&]: changes `text` and `first`
        text += (first ? "" : " ") + item;
        first = false;
    };
    for (Floor floor = 0; floor < car.floors(); ++floor) {
        if (car.has_car_stop(floor)) add(std::to_string(floor));
        if (car.has_hall_call({floor, Direction::up})) add(std::to_string(floor) + "^");
        if (car.has_hall_call({floor, Direction::down})) add(std::to_string(floor) + "v");
    }
    return text + "]";
}

}  // namespace lift
