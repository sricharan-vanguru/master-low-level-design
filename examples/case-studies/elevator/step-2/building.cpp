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
    // A std::map is sorted by key, so the last entry has the highest index.
    if (!config.express.empty() && config.express.rbegin()->first >= config.car_starts.size()) {
        throw std::invalid_argument("an express entry names a car that does not exist");
    }
    for (const auto& entry : config.express) {  // entry.first: car index, entry.second: its floors
        // An empty list would mean "every floor" to Car, which is surely
        // not what an express entry meant.
        if (entry.second.empty()) throw std::invalid_argument("an express car must list its floors");
    }
    std::vector<Car> cars;
    cars.reserve(config.car_starts.size());
    for (std::size_t i = 0; i < config.car_starts.size(); ++i) {
        const auto listed = config.express.find(i);  // end() if car i is not express
        std::set<Floor> serves = listed == config.express.end() ? std::set<Floor>{} : listed->second;
        cars.emplace_back(name_for(i), config.floors, config.car_starts[i], config.door_ticks,
                          std::move(serves));
        if (!cars.back().serves(config.maintenance_floor)) {
            throw std::invalid_argument("every car must serve the maintenance floor");
        }
    }
    return cars;
}

}  // namespace

Building::Building(BuildingConfig config)
    : floors_(config.floors),
      rule_(config.rule),
      maintenance_floor_(config.maintenance_floor),
      cars_(make_cars(config)) {
    // At most one waiting entry per button: two per floor. Reserving that
    // now means push_back on waiting_ never needs to allocate later, so it
    // cannot throw in the middle of handing calls from car to car.
    waiting_.reserve(2 * static_cast<std::size_t>(floors_));
}

std::optional<std::string> Building::floor_problem(Floor floor) const {
    if (floor >= 0 && floor < floors_) return std::nullopt;
    return "There is no floor " + std::to_string(floor) + " (floors are 0 to " +
           std::to_string(floors_ - 1) + ").";
}

// [snippet:choose-car]
// Scores every car that can take the call with the building's rule and
// takes the lowest. Ties go to the car nearer the call, then to the car
// with the lower index (A before B). std::tuple compares element by
// element, left to right, which is exactly that order. Nothing here is
// random, so the same state always gives the same car.
// Step 2: a car can take the call only if it is in service and serves the
// floor; this filter is here, not in the rules, so every rule gets it.
// Empty if no car can take the call now.
std::optional<std::size_t> Building::choose_car(HallCall call) const noexcept {
    std::optional<std::size_t> best;
    std::tuple<int, int, std::size_t> best_key{};
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        const Car& candidate = cars_[i];
        if (!candidate.in_service() || !candidate.serves(call.floor)) continue;
        const std::tuple<int, int, std::size_t> key{
            rule_(candidate, call), std::abs(candidate.floor() - call.floor), i};
        if (!best || key < best_key) {
            best = i;
            best_key = key;
        }
    }
    return best;
}
// [/snippet:choose-car]

// Gives a call to the best car, or keeps it waiting. Cannot throw: the
// floor was checked when the call was accepted, the rules are noexcept,
// choose_car picks only a car that can take the call, and waiting_ has
// room reserved (one entry per button, and a call is never in two places).
void Building::assign_or_wait(HallCall call) {
    if (const std::optional<std::size_t> chosen = choose_car(call)) {
        cars_[*chosen].add_hall_call(call);
    } else {
        waiting_.push_back(call);
    }
}

// [snippet:hall-call]
// Checks first, then builds the answer (the only step that can throw,
// because building a string allocates), and changes a car or the waiting
// list last. If anything throws, nothing has changed.
Answer Building::hall_call(Floor floor, Direction direction) {
    if (std::optional<std::string> problem = floor_problem(floor)) return refused(std::move(*problem));
    if (direction == Direction::up && floor == floors_ - 1) {
        return refused("There is no up button on the top floor.");
    }
    if (direction == Direction::down && floor == 0) {
        return refused("There is no down button on floor 0.");
    }
    bool anyone_serves = false;
    for (const Car& each : cars_) anyone_serves = anyone_serves || each.serves(floor);
    if (!anyone_serves) return refused("No car stops at floor " + std::to_string(floor) + ".");

    const HallCall call{floor, direction};
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        if (cars_[i].has_hall_call(call)) {
            return Answer{true, "Already called: car " + cars_[i].name() + " is coming.", i};
        }
    }
    for (const HallCall& kept : waiting_) {
        if (kept.floor == floor && kept.direction == direction) {
            return Answer{true, "Already called: waiting for a car.", std::nullopt};
        }
    }
    // The rule for a call no car can take now: the floor is served by some
    // car (checked above), so one will come back. Keep the call, rather
    // than refuse it and make the person press again later.
    const std::optional<std::size_t> chosen = choose_car(call);
    Answer answer = chosen ? Answer{true, "Car " + cars_[*chosen].name() + " takes the call.", chosen}
                           : Answer{true, "No car can come now: the call waits.", std::nullopt};
    assign_or_wait(call);  // the same choice again; cannot throw (see assign_or_wait)
    return answer;
}
// [/snippet:hall-call]

Answer Building::car_call(std::size_t index, Floor floor) {
    if (index >= cars_.size()) return refused("There is no car " + std::to_string(index) + ".");
    if (std::optional<std::string> problem = floor_problem(floor)) return refused(std::move(*problem));
    Car& target = cars_[index];
    if (!target.in_service()) return refused("Car " + target.name() + " is out of service.");
    if (!target.serves(floor)) {
        return refused("Car " + target.name() + " does not stop at floor " +
                       std::to_string(floor) + ".");
    }
    Answer answer{true, "Car " + target.name() + " will stop at " + std::to_string(floor) + ".", index};
    target.add_car_stop(floor);
    return answer;
}

// [snippet:take-out]
// Everything that can throw comes first: copying the car's hall calls and
// building the answer both allocate. Only then does any state change, and
// from there on nothing can throw (take_out_of_service clears flags;
// assign_or_wait cannot throw), so a failure leaves every car as it was,
// and success never loses a call half-way.
Answer Building::take_out_of_service(std::size_t index) {
    if (index >= cars_.size()) return refused("There is no car " + std::to_string(index) + ".");
    Car& target = cars_[index];
    if (!target.in_service()) return refused("Car " + target.name() + " is already out of service.");
    const std::vector<HallCall> handed_back = target.hall_calls();
    Answer answer{true,
                  "Car " + target.name() + " goes out of service and hands back " +
                      std::to_string(handed_back.size()) +
                      (handed_back.size() == 1 ? " hall call." : " hall calls."),
                  index};
    target.take_out_of_service(maintenance_floor_);  // the car is now never chosen
    for (const HallCall call : handed_back) assign_or_wait(call);
    return answer;
}
// [/snippet:take-out]

// [snippet:return-to-service]
// Waiting calls are offered again, oldest first. The loop keeps the ones
// still waiting at the front of the vector (`kept` counts them) and then
// cuts the rest off; shrinking a vector never allocates.
Answer Building::return_to_service(std::size_t index) {
    if (index >= cars_.size()) return refused("There is no car " + std::to_string(index) + ".");
    Car& target = cars_[index];
    if (target.in_service()) return refused("Car " + target.name() + " is in service.");
    if (target.state() != CarState::out_of_service) {
        return refused("Car " + target.name() + " is still on its way to the maintenance floor.");
    }
    Answer answer{true, "Car " + target.name() + " is back in service.", index};
    target.return_to_service();
    std::size_t kept = 0;
    for (const HallCall call : waiting_) {
        if (const std::optional<std::size_t> chosen = choose_car(call)) {
            cars_[*chosen].add_hall_call(call);
        } else {
            waiting_[kept++] = call;  // still no car: keep it, in order
        }
    }
    waiting_.resize(kept);
    return answer;
}
// [/snippet:return-to-service]

void Building::tick() {
    ++now_;
    for (Car& each : cars_) each.step();  // cars do not affect each other, so order does not matter
}

bool Building::settled() const noexcept {
    for (const Car& each : cars_) {
        if (each.has_stops()) return false;
        if (each.state() == CarState::out_of_service) continue;  // parked: done
        // Busy, or taken out and still to park.
        if (each.state() != CarState::idle || !each.in_service()) return false;
    }
    return waiting_.empty();
}

std::string Building::describe() const {
    std::string line = "t=" + std::to_string(now_);
    for (const Car& each : cars_) line += " | " + lift::describe(each);
    if (!waiting_.empty()) {
        line += " | waiting [";
        for (std::size_t i = 0; i < waiting_.size(); ++i) {
            line += (i == 0 ? "" : " ") + std::to_string(waiting_[i].floor) +
                    (waiting_[i].direction == Direction::up ? "^" : "v");
        }
        line += "]";
    }
    return line;
}

}  // namespace lift
