#pragma once

// CS-12 step 1: the building owns the cars, checks every request, gives
// each hall call to one car, and advances simulated time. Time moves only
// when someone calls tick(), so a run is a pure function of its inputs:
// no threads, no clocks, the same trace every time.

#include <cstddef>
#include <optional>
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
    // named A to Z), no rule, or anything a Car refuses.
    explicit Building(BuildingConfig config);

    // A hall call: someone on `floor` pressed up or down. Refused for a
    // floor that does not exist, or a direction that leads nowhere (up on
    // the top floor, down on floor 0). Pressing a lit button again is
    // accepted and changes nothing.
    Answer hall_call(Floor floor, Direction direction);
    // A car call: someone inside car `index` pressed `floor`. Refused for
    // a car or a floor that does not exist.
    Answer car_call(std::size_t index, Floor floor);

    // Advance every car by one step.
    void tick();

    [[nodiscard]] int now() const noexcept { return now_; }
    [[nodiscard]] int floors() const noexcept { return floors_; }
    [[nodiscard]] std::size_t car_count() const noexcept { return cars_.size(); }
    [[nodiscard]] const Car& car(std::size_t index) const { return cars_.at(index); }
    // True when no car has a stop left and every car is idle.
    [[nodiscard]] bool settled() const noexcept;
    // One trace line: the time and every car, such as "t=3 | A 2 up [5] | B 0 idle []".
    [[nodiscard]] std::string describe() const;

private:
    [[nodiscard]] std::optional<std::string> floor_problem(Floor floor) const;
    [[nodiscard]] std::size_t choose_car(HallCall call) const noexcept;

    int floors_;
    CostRule rule_;
    std::vector<Car> cars_;
    int now_ = 0;  // ticks so far
};
// [/snippet:building]

}  // namespace lift
