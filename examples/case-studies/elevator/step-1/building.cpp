#include "building.hpp"

#include <cstdlib>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace lift {

namespace {

Answer refused(std::string why) { return Answer{false, std::move(why), std::nullopt}; }

std::string name_for(std::size_t index) {
    // Cars are named A, B, C, ... ; static_cast because 'A' + index is a
    // std::size_t, and the constructor has checked that index < 26.
    return std::string(1, static_cast<char>('A' + index));
}

// Builds every car into a local vector first: if any car is refused, the
// exception leaves before a Building exists, and nothing leaks.
std::vector<Car> make_cars(const BuildingConfig& config) {
    if (config.car_starts.empty()) throw std::invalid_argument("a building needs at least one car");
    if (config.car_starts.size() > 26) throw std::invalid_argument("at most 26 cars (A to Z)");
    if (config.rule == nullptr) throw std::invalid_argument("a building needs a dispatch rule");
    std::vector<Car> cars;
    cars.reserve(config.car_starts.size());
    for (std::size_t i = 0; i < config.car_starts.size(); ++i) {
        cars.emplace_back(name_for(i), config.floors, config.car_starts[i], config.door_ticks);
    }
    return cars;
}

}  // namespace

Building::Building(BuildingConfig config)
    : floors_(config.floors), rule_(config.rule), cars_(make_cars(config)) {}

std::optional<std::string> Building::floor_problem(Floor floor) const {
    if (floor >= 0 && floor < floors_) return std::nullopt;
    return "There is no floor " + std::to_string(floor) + " (floors are 0 to " +
           std::to_string(floors_ - 1) + ").";
}

// [snippet:choose-car]
// Scores every car with the building's rule and takes the lowest. Ties go
// to the car nearer the call, then to the car with the lower index (A
// before B). std::tuple compares element by element, left to right, which
// is exactly that order. Nothing here is random, so the same state always
// gives the same car.
std::size_t Building::choose_car(HallCall call) const noexcept {
    std::size_t best = 0;
    std::tuple<int, int, std::size_t> best_key{};
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        const Car& candidate = cars_[i];
        const std::tuple<int, int, std::size_t> key{
            rule_(candidate, call), std::abs(candidate.floor() - call.floor), i};
        if (i == 0 || key < best_key) {
            best = i;
            best_key = key;
        }
    }
    return best;
}
// [/snippet:choose-car]

// [snippet:hall-call]
// Checks first, then builds the answer (the only step that can throw,
// because building a string allocates), and changes a car last. If
// anything throws, no car has changed.
Answer Building::hall_call(Floor floor, Direction direction) {
    if (std::optional<std::string> problem = floor_problem(floor)) return refused(std::move(*problem));
    if (direction == Direction::up && floor == floors_ - 1) {
        return refused("There is no up button on the top floor.");
    }
    if (direction == Direction::down && floor == 0) {
        return refused("There is no down button on floor 0.");
    }
    const HallCall call{floor, direction};
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        if (cars_[i].has_hall_call(call)) {
            return Answer{true, "Already called: car " + cars_[i].name() + " is coming.", i};
        }
    }
    const std::size_t chosen = choose_car(call);
    Answer answer{true, "Car " + cars_[chosen].name() + " takes the call.", chosen};
    cars_[chosen].add_hall_call(call);  // the floor was checked above, so this cannot throw
    return answer;
}
// [/snippet:hall-call]

Answer Building::car_call(std::size_t index, Floor floor) {
    if (index >= cars_.size()) return refused("There is no car " + std::to_string(index) + ".");
    if (std::optional<std::string> problem = floor_problem(floor)) return refused(std::move(*problem));
    Car& target = cars_[index];
    Answer answer{true, "Car " + target.name() + " will stop at " + std::to_string(floor) + ".", index};
    target.add_car_stop(floor);
    return answer;
}

void Building::tick() {
    ++now_;
    for (Car& each : cars_) each.step();  // cars do not affect each other, so order does not matter
}

bool Building::settled() const noexcept {
    for (const Car& each : cars_) {
        if (each.has_stops() || each.state() != CarState::idle) return false;
    }
    return true;
}

std::string Building::describe() const {
    std::string line = "t=" + std::to_string(now_);
    for (const Car& each : cars_) line += " | " + lift::describe(each);
    return line;
}

}  // namespace lift
