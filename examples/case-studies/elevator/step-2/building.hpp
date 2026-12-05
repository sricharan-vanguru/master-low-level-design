#pragma once

// CS-12 step 2: the building owns the cars, checks every request, gives
// each hall call to one car that can serve it, takes cars out of service
// and back, and advances simulated time. Time moves only
// when someone calls tick(), so a run is a pure function of its inputs:
// no threads, no clocks, the same trace every time.

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "car.hpp"
#include "dispatch.hpp"

namespace lift {

struct BuildingConfig {
    int floors = 10;                    // floors 0 to floors - 1
    int door_ticks = 2;                 // ticks the doors stay open at a stop
    std::vector<Floor> car_starts{0, 0};  // one entry per car: where it starts
    CostRule rule = nearest_car;        // how a hall call chooses its car
    // Step 2: express cars, by index. Each listed car stops only at its
    // listed floors; every other car stops everywhere.
    std::map<std::size_t, std::set<Floor>> express;
    Floor maintenance_floor = 0;  // where a car out of service parks; every car must serve it
};

// The answer to a request. A refused request changes nothing, and `text`
// says why. An accepted hall call names the car that will answer it.
struct Answer {
    bool accepted = false;
    std::string text;
    std::optional<std::size_t> car;  // index of the car, for hall calls
};

// [snippet:building]
class Building {
public:
    // Throws std::invalid_argument for no cars, more than 26 (they are
    // named A to Z), no rule, an express entry for a car that does not
    // exist or lists no floors, a car that does not serve the maintenance
    // floor, or anything a Car refuses.
    explicit Building(BuildingConfig config);

    // A hall call: someone on `floor` pressed up or down. Refused for a
    // floor that does not exist, a direction that leads nowhere (up on the
    // top floor, down on floor 0), or a floor no car serves. Pressing a lit
    // button again is accepted and changes nothing. Step 2: the call goes
    // only to a car in service that serves the floor; if every such car is
    // out of service, the call is accepted and waits (see waiting()).
    Answer hall_call(Floor floor, Direction direction);
    // A car call: someone inside car `index` pressed `floor`. Refused for
    // a car or a floor that does not exist, a floor the car skips, or a car
    // out of service.
    Answer car_call(std::size_t index, Floor floor);

    // [snippet:maintenance-api]
    // Step 2. Takes a car out of service: its hall calls are handed back at
    // once and given to other cars by the usual rule (or wait if none can
    // take them); its car stops are finished first; then it parks at the
    // maintenance floor with its doors open. Refused for a car that does
    // not exist or is already out of service.
    Answer take_out_of_service(std::size_t index);
    // Step 2. Returns a parked car to service and offers it, with the other
    // cars, every waiting call, oldest first. Refused for a car that does
    // not exist, is in service, or is still on its way to park.
    Answer return_to_service(std::size_t index);
    // Hall calls accepted while no car that serves their floor was in
    // service, oldest first.
    [[nodiscard]] const std::vector<HallCall>& waiting() const noexcept { return waiting_; }
    // [/snippet:maintenance-api]

    // Advance every car by one step.
    void tick();

    [[nodiscard]] int now() const noexcept { return now_; }
    [[nodiscard]] int floors() const noexcept { return floors_; }
    [[nodiscard]] std::size_t car_count() const noexcept { return cars_.size(); }
    [[nodiscard]] const Car& car(std::size_t index) const { return cars_.at(index); }
    // True when there is nothing left to do: no car has a stop, no call
    // waits, and every car is idle in service or parked out of service.
    [[nodiscard]] bool settled() const noexcept;
    // One trace line: the time and every car, such as "t=3 | A 2 up [5] | B 0 idle []",
    // then "| waiting [4^]" if any calls are waiting.
    [[nodiscard]] std::string describe() const;

private:
    [[nodiscard]] std::optional<std::string> floor_problem(Floor floor) const;
    [[nodiscard]] std::optional<std::size_t> choose_car(HallCall call) const noexcept;
    void assign_or_wait(HallCall call);

    int floors_;
    CostRule rule_;
    Floor maintenance_floor_;
    std::vector<Car> cars_;
    std::vector<HallCall> waiting_;  // capacity reserved in the constructor
    int now_ = 0;  // ticks so far
};
// [/snippet:building]

}  // namespace lift
