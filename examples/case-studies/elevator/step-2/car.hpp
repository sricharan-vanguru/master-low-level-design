#pragma once

// CS-12 step 2: step 1, with express cars (a car serves only a listed set
// of floors) and maintenance (a car taken out of service lets its
// passengers out, parks with its doors open, and ignores calls until it is
// returned). A car knows its floor, its state, the direction it is
// committed to, and the stops it still has to make. It never moves by
// itself: Building::tick calls step() once per tick, and step() does one
// small piece of work: it moves at most one floor (opening the doors if it
// arrives at a stop), or counts down the open doors and, when they close,
// decides what to do next.

#include <optional>
#include <set>
#include <string>
#include <vector>

namespace lift {

using Floor = int;  // floors are numbered 0 (the lobby) to floors - 1

enum class Direction { up, down };

[[nodiscard]] constexpr Direction opposite(Direction direction) noexcept {
    return direction == Direction::up ? Direction::down : Direction::up;
}

// A hall call: someone waiting on `floor` pressed the up or the down
// button. A car call (a button inside the car) is just a floor.
struct HallCall {
    Floor floor = 0;
    Direction direction = Direction::up;
};

// [snippet:car-state]
// What a car is doing between two ticks. The doors are open in exactly two
// states, doors_open and out_of_service, so "never move with the doors
// open" is the same as "never change floor in a tick that starts in either".
enum class CarState {
    idle,         // doors closed and not travelling: waiting, or about to decide
    moving_up,    // doors closed, travelling up: the next tick moves it one floor up
    moving_down,  // the same, downwards
    doors_open,   // stopped at a floor with the doors open for a fixed number of ticks
    out_of_service,  // step 2: parked at the maintenance floor, doors open, ignoring calls
};

// True if a car may go straight from `from` to `to`. Car::go asks this
// before every change of state, so the table below is the whole state
// machine: any other change is a bug and throws std::logic_error.
//   idle            -> moving_up, moving_down, doors_open, out_of_service
//   moving_*        -> doors_open, idle (idle: its stops ahead were handed back)
//   doors_open      -> idle, moving_up, moving_down, doors_open (open again),
//                      out_of_service
//   out_of_service  -> idle (returned to service: the doors close)
// A moving car still cannot reverse without stopping first.
[[nodiscard]] bool legal_transition(CarState from, CarState to) noexcept;
// [/snippet:car-state]

[[nodiscard]] std::string to_string(CarState state);

// [snippet:car-class]
// One car. The building checks every request before passing it on; the
// car checks floors again (std::out_of_range) so that it can never index
// outside its own table of stops. The car is copyable, which lets a test
// keep a copy from before a tick and compare it with the car after it.
class Car {
public:
    // `serves` lists the floors the car stops at; empty means every floor.
    // Throws std::invalid_argument for fewer than two floors, a start floor
    // outside the building or not served, a listed floor outside the
    // building, or doors that stay open for less than a tick.
    Car(std::string label, int floors, Floor start, int door_ticks, std::set<Floor> serves = {});

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] Floor floor() const noexcept { return floor_; }
    // How many floors the building has (one entry per floor in stops_).
    [[nodiscard]] int floors() const noexcept { return static_cast<int>(stops_.size()); }
    [[nodiscard]] CarState state() const noexcept { return state_; }
    // The way the car is going, or was last going. It still has a value
    // when the car has no stops, so treat it as a hint in that case.
    [[nodiscard]] Direction direction() const noexcept { return direction_; }

    // Step 2. False for a floor the car skips, or one not in the building.
    [[nodiscard]] bool serves(Floor floor) const noexcept { return serves_.contains(floor); }
    // False from take_out_of_service until return_to_service.
    [[nodiscard]] bool in_service() const noexcept { return !taken_out_; }

    // Throw std::out_of_range for a floor that is not in the building.
    [[nodiscard]] bool has_car_stop(Floor floor) const;
    [[nodiscard]] bool has_hall_call(HallCall call) const;

    // Stops still to make: car stops plus hall calls, each counted once.
    [[nodiscard]] int pending() const noexcept;
    [[nodiscard]] bool has_stops() const noexcept { return pending() > 0; }

    // The farthest floor beyond the car's floor, in `direction`, that has
    // any stop (car stop, up call, or down call); empty if there is none.
    [[nodiscard]] std::optional<Floor> farthest_stop(Direction direction) const noexcept;

    // Add a stop. If the doors are already open on that floor (and, for a
    // hall call, the car is going that way), the request is served at once
    // and nothing is stored. Throw std::out_of_range, changing nothing, for
    // a floor that is not in the building. Step 2: throw, changing nothing,
    // std::invalid_argument for a floor the car skips and std::logic_error
    // if the car is out of service. The building refuses both with a reason
    // first; these checks keep the car's own rules safe from any caller.
    void add_car_stop(Floor floor);
    void add_hall_call(HallCall call);

    // Step 2. The hall calls the car holds, lowest floor first, up before
    // down. Allocates, and changes nothing.
    [[nodiscard]] std::vector<HallCall> hall_calls() const;
    // Drops every hall call (the building hands them to other cars) and
    // keeps the car stops: the people inside still get out where they
    // asked. After the last one, the car goes to `parking`, opens its doors,
    // and parks (out_of_service). Throws, changing nothing,
    // std::invalid_argument if the car does not serve `parking` and
    // std::logic_error if the car is already out of service. Cannot fail
    // after those checks: it only clears flags.
    void take_out_of_service(Floor parking);
    // Only for a parked car: the doors close and it takes calls again.
    // Throws std::logic_error, changing nothing, for any other car.
    void return_to_service();

    // One tick of simulated time. See car.cpp for what each state does.
    void step();

private:
    // What is waiting on one floor. One of these per floor, made in the
    // constructor, so adding or serving a stop later never allocates.
    struct Stops {
        bool car = false;   // someone inside wants to get out here
        bool up = false;    // someone here wants to go up
        bool down = false;  // someone here wants to go down
    };
    static bool& call_flag(Stops& stops, Direction direction) noexcept;
    static bool call_flag(const Stops& stops, Direction direction) noexcept;
    Stops& stops_at(Floor floor);
    [[nodiscard]] const Stops& stops_at(Floor floor) const;

    void check_can_take(Floor floor) const;
    [[nodiscard]] bool wants_to_stop_here() const;
    [[nodiscard]] std::optional<Direction> next_direction() const noexcept;
    void open_doors();
    void serve_here();
    void leave_floor();
    void move_one_floor();
    void go(CarState next);

    std::string name_;
    int door_ticks_;      // how many ticks the doors stay open at each stop
    Floor floor_;
    CarState state_ = CarState::idle;
    Direction direction_ = Direction::up;
    int door_ticks_left_ = 0;  // counts down while the doors are open
    std::vector<Stops> stops_;  // index = floor number
    std::set<Floor> serves_;    // step 2: the floors this car stops at
    bool taken_out_ = false;    // step 2: out of service, parked or on its way
    Floor parking_ = 0;         // step 2: where to park once taken out
};
// [/snippet:car-class]

// One line for traces: name, floor, state, and stops, such as
// "A 3 up [2v 5 7^]" (down call at 2, car stop at 5, up call at 7),
// lowest floor first. A car taken out of service but not yet parked shows
// "leaving" after its state.
[[nodiscard]] std::string describe(const Car& car);

}  // namespace lift
