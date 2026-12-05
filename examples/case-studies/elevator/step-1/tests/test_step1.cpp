// Step 1 tests, named after the acceptance criteria on the CS-12 page:
//   ac_1_*  requests are checked, and refused with a reason
//   ac_2_*  each car is a state machine that moves one floor per tick
//   ac_3_*  collective control: stops in the car's direction come first
//   ac_4_*  dispatch: one car per hall call, by a cost rule and a tie-break
//   ac_5_*  the simulation: every request served, the same trace every run

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "building.hpp"
#include "lld_test.hpp"

using namespace lift;

namespace lift {
std::ostream& operator<<(std::ostream& out, CarState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, Direction d) {
    return out << (d == Direction::up ? "up" : "down");
}
}  // namespace lift

namespace {

Building make(int floors, std::vector<Floor> starts, CostRule rule = nearest_car, int door_ticks = 2) {
    return Building(BuildingConfig{floors, door_ticks, std::move(starts), rule});
}

std::size_t car_of(const Answer& answer) { return answer.car.value_or(99); }

// Ticks until the building has nothing left to do, recording each floor
// where car `index` opens its doors after they were closed. Stops at `limit`.
std::vector<Floor> openings(Building& building, std::size_t index, int limit = 200) {
    std::vector<Floor> floors;
    for (int i = 0; i < limit && !building.settled(); ++i) {
        const bool was_open = building.car(index).state() == CarState::doors_open;
        building.tick();
        const Car& car = building.car(index);
        if (car.state() == CarState::doors_open && !was_open) floors.push_back(car.floor());
    }
    return floors;
}

// [snippet:invariants]
// Checks, for one car, the rules that must hold across every tick. `before`
// is a copy of the car taken just before the tick. Returns a description
// of the first broken rule, or an empty string.
std::string broken_rule(const Car& before, const Car& after) {
    const int moved = after.floor() - before.floor();
    if (moved < -1 || moved > 1) return "moved more than one floor";
    if (moved != 0 && before.state() == CarState::doors_open) return "moved with its doors open";
    if (after.state() != before.state() && !legal_transition(before.state(), after.state())) {
        return "illegal transition " + to_string(before.state()) + " -> " + to_string(after.state());
    }
    if (moved != 0) {
        // Arriving at a floor that was a stop in the direction of travel
        // (a car stop, or a hall call going the same way) must open the doors.
        const Direction way = moved > 0 ? Direction::up : Direction::down;
        const bool was_a_stop = before.has_car_stop(after.floor()) ||
                                before.has_hall_call({after.floor(), way});
        if (was_a_stop && after.state() != CarState::doors_open) return "skipped a stop";
    }
    return "";
}
// [/snippet:invariants]

// An accepted request and the tick at which it was accepted.
struct Request {
    bool hall = false;
    std::size_t car = 0;  // for a car call
    HallCall call;        // for a car call, only the floor is used
    int since = 0;
};

bool pending(const Building& building, const Request& request) {
    if (!request.hall) return building.car(request.car).has_car_stop(request.call.floor);
    for (std::size_t i = 0; i < building.car_count(); ++i) {
        if (building.car(i).has_hall_call(request.call)) return true;
    }
    return false;
}

struct RunResult {
    std::vector<std::string> trace;  // building.describe() after every tick
    int violations = 0;
    int worst_wait = 0;  // the longest any request waited, in ticks
    int late = 0;        // requests that waited longer than the bound
    int accepted = 0;
};

// [snippet:random-run]
// A seeded random run: for `ticks` ticks, sometimes press a random hall
// button and sometimes a random button in a random car, then tick and
// check every car. Then run on with no new requests until the building
// settles. std::mt19937 gives the same numbers for the same seed on every
// platform; `rng() % n` is used instead of a distribution object because
// distributions may differ between standard libraries.
RunResult random_run(std::uint32_t seed, CostRule rule, int ticks = 600) {
    const int floors = 10;
    const int door_ticks = 2;
    // A generous bound, 180 ticks here. Collective control reaches a stop
    // within 2 * (floors - 1) = 18 floors of travel (the page says why), and
    // a floor costs at most 1 + 2 * door_ticks = 5 ticks (the move and two
    // openings), so the argued worst case is about 90 ticks: twice that.
    const int bound = 6 * floors * (door_ticks + 1);
    Building building = make(floors, {0, 4, 9}, rule, door_ticks);
    std::mt19937 rng(seed);
    const auto pick = [&rng](int n) { return static_cast<int>(rng() % static_cast<std::uint32_t>(n)); };

    RunResult result;
    std::vector<Request> open;
    const auto record = [&](bool hall, std::size_t car, HallCall call, const Answer& answer) {
        if (!answer.accepted) return;
        ++result.accepted;
        open.push_back(Request{hall, car, call, building.now()});
    };
    for (int t = 0; t < ticks + 10 * bound; ++t) {
        if (t >= ticks && building.settled()) break;
        if (t < ticks && pick(10) < 3) {
            const HallCall call{pick(floors), pick(2) == 0 ? Direction::up : Direction::down};
            record(true, 0, call, building.hall_call(call.floor, call.direction));
        }
        if (t < ticks && pick(10) < 3) {
            const std::size_t car = static_cast<std::size_t>(pick(3));
            const Floor floor = pick(floors);
            record(false, car, HallCall{floor, Direction::up}, building.car_call(car, floor));
        }
        std::vector<Car> before;
        for (std::size_t i = 0; i < building.car_count(); ++i) before.push_back(building.car(i));
        building.tick();
        result.trace.push_back(building.describe());
        for (std::size_t i = 0; i < building.car_count(); ++i) {
            const std::string broken = broken_rule(before[i], building.car(i));
            if (!broken.empty()) {
                if (result.violations == 0) std::cerr << "  t=" << building.now() << ": " << broken << "\n";
                ++result.violations;
            }
        }
        // Drop the requests that are now served; count the ones too late.
        std::vector<Request> still_open;
        for (const Request& request : open) {
            const int waited = building.now() - request.since;
            if (pending(building, request)) {
                if (waited > bound) {
                    ++result.late;
                } else {
                    still_open.push_back(request);
                }
            } else if (waited > result.worst_wait) {
                result.worst_wait = waited;
            }
        }
        open = std::move(still_open);
    }
    result.late += static_cast<int>(open.size());  // never served at all
    return result;
}
// [/snippet:random-run]

}  // namespace

// --- ac_1: requests -------------------------------------------------------

LLD_TEST(ac_1_1_a_hall_call_is_given_to_exactly_one_car) {
    Building building = make(10, {0, 9});
    const Answer answer = building.hall_call(6, Direction::up);
    LLD_CHECK(answer.accepted);
    LLD_CHECK_EQ(car_of(answer), std::size_t{1});  // B at 9 is 3 floors away, A at 0 is 6
    LLD_CHECK(building.car(1).has_hall_call({6, Direction::up}));
    LLD_CHECK(!building.car(0).has_hall_call({6, Direction::up}));
}

LLD_TEST(ac_1_2_a_car_call_adds_a_stop_to_that_car_only) {
    Building building = make(10, {0, 0});
    const Answer answer = building.car_call(1, 7);
    LLD_CHECK(answer.accepted);
    LLD_CHECK(building.car(1).has_car_stop(7));
    LLD_CHECK(!building.car(0).has_car_stop(7));
}

LLD_TEST(ac_1_3_floors_that_do_not_exist_are_refused_with_a_reason) {
    Building building = make(10, {0, 9});
    const Answer high = building.hall_call(10, Direction::down);
    LLD_CHECK(!high.accepted);
    LLD_CHECK_EQ(high.text, std::string("There is no floor 10 (floors are 0 to 9)."));
    LLD_CHECK(!building.hall_call(-1, Direction::up).accepted);
    LLD_CHECK(!building.car_call(0, 10).accepted);
    const Answer low = building.car_call(1, -1);
    LLD_CHECK_EQ(low.text, std::string("There is no floor -1 (floors are 0 to 9)."));
    LLD_CHECK(!building.car(0).has_stops());  // nothing changed
    LLD_CHECK(!building.car(1).has_stops());
}

LLD_TEST(ac_1_4_a_direction_that_leads_nowhere_is_refused) {
    Building building = make(10, {0});
    const Answer top = building.hall_call(9, Direction::up);
    LLD_CHECK(!top.accepted);
    LLD_CHECK_EQ(top.text, std::string("There is no up button on the top floor."));
    const Answer bottom = building.hall_call(0, Direction::down);
    LLD_CHECK(!bottom.accepted);
    LLD_CHECK_EQ(bottom.text, std::string("There is no down button on floor 0."));
    LLD_CHECK(building.hall_call(9, Direction::down).accepted);
    LLD_CHECK(building.hall_call(0, Direction::up).accepted);
}

LLD_TEST(ac_1_5_a_car_that_does_not_exist_is_refused) {
    Building building = make(10, {0, 0});
    const Answer answer = building.car_call(2, 5);
    LLD_CHECK(!answer.accepted);
    LLD_CHECK_EQ(answer.text, std::string("There is no car 2."));
}

LLD_TEST(ac_1_6_pressing_a_lit_button_again_changes_nothing) {
    Building building = make(10, {0, 9});
    const Answer first = building.hall_call(3, Direction::up);
    const Answer again = building.hall_call(3, Direction::up);
    LLD_CHECK(again.accepted);
    LLD_CHECK_EQ(car_of(again), car_of(first));
    LLD_CHECK_EQ(building.car(0).pending() + building.car(1).pending(), 1);
}

LLD_TEST(ac_1_7_a_bad_building_is_refused) {
    LLD_CHECK_THROWS(make(1, {0}), std::invalid_argument);         // one floor
    LLD_CHECK_THROWS(make(10, {10}), std::invalid_argument);       // start above the top
    LLD_CHECK_THROWS(make(10, {-1}), std::invalid_argument);       // start below 0
    LLD_CHECK_THROWS(make(10, {0}, nearest_car, 0), std::invalid_argument);  // doors never open
    LLD_CHECK_THROWS(make(10, {}), std::invalid_argument);         // no cars
    LLD_CHECK_THROWS(make(10, std::vector<Floor>(27, 0)), std::invalid_argument);
    LLD_CHECK_THROWS(make(10, {0}, nullptr), std::invalid_argument);
}

// --- ac_2: the car as a state machine ----------------------------------------

LLD_TEST(ac_2_1_a_car_moves_one_floor_per_tick) {
    Building building = make(10, {0});
    static_cast<void>(building.car_call(0, 4));
    for (Floor expected = 1; expected <= 4; ++expected) {
        building.tick();
        LLD_CHECK_EQ(building.car(0).floor(), expected);
    }
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);  // arrives and opens in one tick
}

LLD_TEST(ac_2_2_doors_stay_open_for_the_set_number_of_ticks) {
    for (int door_ticks : {1, 2, 3}) {
        Building building = make(10, {0}, nearest_car, door_ticks);
        static_cast<void>(building.car_call(0, 2));
        building.tick();
        building.tick();  // arrives at 2
        int open = 0;
        while (building.car(0).state() == CarState::doors_open) {
            ++open;
            building.tick();
        }
        LLD_CHECK_EQ(open, door_ticks);
        LLD_CHECK_EQ(building.car(0).state(), CarState::idle);
    }
}

LLD_TEST(ac_2_3_a_car_never_moves_with_its_doors_open) {
    Building building = make(10, {0}, nearest_car, 3);
    static_cast<void>(building.car_call(0, 0));  // idle at 0: opens on the next tick
    building.tick();
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    static_cast<void>(building.car_call(0, 5));  // a stop elsewhere, while the doors are open
    building.tick();
    building.tick();
    LLD_CHECK_EQ(building.car(0).floor(), 0);  // still open: has not moved
    building.tick();                            // the doors close and the car sets off...
    LLD_CHECK_EQ(building.car(0).state(), CarState::moving_up);
    LLD_CHECK_EQ(building.car(0).floor(), 0);  // ...but moves only on the next tick
    building.tick();
    LLD_CHECK_EQ(building.car(0).floor(), 1);
}

LLD_TEST(ac_2_4_only_legal_transitions_are_allowed) {
    using S = CarState;
    LLD_CHECK(legal_transition(S::idle, S::moving_up));
    LLD_CHECK(legal_transition(S::idle, S::moving_down));
    LLD_CHECK(legal_transition(S::idle, S::doors_open));
    LLD_CHECK(legal_transition(S::moving_up, S::doors_open));
    LLD_CHECK(legal_transition(S::moving_down, S::doors_open));
    LLD_CHECK(legal_transition(S::doors_open, S::idle));
    LLD_CHECK(legal_transition(S::doors_open, S::moving_up));
    LLD_CHECK(legal_transition(S::doors_open, S::moving_down));
    LLD_CHECK(legal_transition(S::doors_open, S::doors_open));
    // A moving car cannot reverse, or stop without opening its doors.
    LLD_CHECK(!legal_transition(S::moving_up, S::moving_down));
    LLD_CHECK(!legal_transition(S::moving_down, S::moving_up));
    LLD_CHECK(!legal_transition(S::moving_up, S::idle));
    LLD_CHECK(!legal_transition(S::moving_down, S::idle));
    LLD_CHECK(!legal_transition(S::idle, S::idle));
}

LLD_TEST(ac_2_5_an_idle_car_with_nothing_to_do_stays_put) {
    Building building = make(10, {3});
    for (int i = 0; i < 5; ++i) building.tick();
    LLD_CHECK_EQ(building.car(0).floor(), 3);
    LLD_CHECK_EQ(building.car(0).state(), CarState::idle);
    LLD_CHECK(building.settled());
}

LLD_TEST(ac_2_6_a_request_the_open_doors_already_serve_is_served_at_once) {
    Building building = make(10, {0});
    static_cast<void>(building.car_call(0, 3));
    static_cast<void>(building.car_call(0, 8));
    for (int i = 0; i < 3; ++i) building.tick();  // open at 3, going up
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    static_cast<void>(building.car_call(0, 3));                  // pressed inside, already here
    static_cast<void>(building.hall_call(3, Direction::up));    // going up, and so is the car
    static_cast<void>(building.hall_call(3, Direction::down));  // the other way, stop 8 is ahead
    LLD_CHECK(!building.car(0).has_car_stop(3));
    LLD_CHECK(!building.car(0).has_hall_call({3, Direction::up}));
    LLD_CHECK(building.car(0).has_hall_call({3, Direction::down}));  // served on the way back
}

// --- ac_3: collective control ------------------------------------------------

LLD_TEST(ac_3_1_a_car_finishes_its_direction_before_reversing) {
    Building building = make(10, {0});
    static_cast<void>(building.car_call(0, 6));
    building.tick();
    building.tick();  // at 2, going up
    static_cast<void>(building.car_call(0, 1));  // behind
    static_cast<void>(building.car_call(0, 8));  // ahead
    LLD_CHECK(openings(building, 0) == (std::vector<Floor>{6, 8, 1}));
}

LLD_TEST(ac_3_2_a_car_stops_for_a_hall_call_in_its_direction_on_the_way) {
    Building building = make(10, {0});
    static_cast<void>(building.car_call(0, 8));
    static_cast<void>(building.hall_call(4, Direction::up));
    LLD_CHECK(openings(building, 0) == (std::vector<Floor>{4, 8}));
}

LLD_TEST(ac_3_3_a_hall_call_the_other_way_is_passed_and_served_on_the_way_back) {
    Building building = make(10, {0});
    static_cast<void>(building.car_call(0, 8));
    static_cast<void>(building.hall_call(4, Direction::down));
    LLD_CHECK(openings(building, 0) == (std::vector<Floor>{8, 4}));
}

LLD_TEST(ac_3_4_the_car_turns_at_a_call_the_other_way_when_nothing_is_ahead) {
    Building building = make(10, {0});
    static_cast<void>(building.hall_call(6, Direction::down));
    for (int i = 0; i < 6; ++i) building.tick();
    LLD_CHECK_EQ(building.car(0).floor(), 6);
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    LLD_CHECK_EQ(building.car(0).direction(), Direction::down);  // the lantern shows down
    LLD_CHECK(!building.car(0).has_stops());
}

LLD_TEST(ac_3_5_up_and_down_calls_on_one_floor_get_one_opening_each) {
    Building building = make(10, {0});
    static_cast<void>(building.hall_call(5, Direction::up));
    static_cast<void>(building.hall_call(5, Direction::down));
    for (int i = 0; i < 5; ++i) building.tick();
    // First opening: for the people going up; the down call still waits.
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    LLD_CHECK_EQ(building.car(0).direction(), Direction::up);
    LLD_CHECK(building.car(0).has_hall_call({5, Direction::down}));
    building.tick();
    building.tick();  // the first dwell ends: nothing above, so it opens again
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    LLD_CHECK_EQ(building.car(0).direction(), Direction::down);
    LLD_CHECK(!building.car(0).has_stops());
    building.tick();
    building.tick();  // the second dwell ends
    LLD_CHECK_EQ(building.car(0).state(), CarState::idle);
    LLD_CHECK_EQ(building.car(0).floor(), 5);
}

LLD_TEST(ac_3_6_an_idle_car_opens_for_a_call_on_its_own_floor) {
    Building building = make(10, {3});
    static_cast<void>(building.hall_call(3, Direction::down));  // the car last faced up
    building.tick();
    LLD_CHECK_EQ(building.car(0).state(), CarState::doors_open);
    LLD_CHECK_EQ(building.car(0).direction(), Direction::down);
    LLD_CHECK(!building.car(0).has_stops());
}

// --- ac_4: dispatch ----------------------------------------------------------

LLD_TEST(ac_4_1_nearest_car_follows_the_car_route) {
    // Rule values for one car at 3 going up to 8 (after one tick from 2).
    Car car("T", 10, 2, 2);
    car.add_car_stop(8);
    car.step();
    LLD_CHECK_EQ(car.floor(), 3);
    LLD_CHECK_EQ(nearest_car(car, {5, Direction::up}), 2);    // on its way
    LLD_CHECK_EQ(nearest_car(car, {5, Direction::down}), 8);  // to 8 and back: 5 + 3
    LLD_CHECK_EQ(nearest_car(car, {9, Direction::down}), 6);  // turns at 9 itself
    LLD_CHECK_EQ(nearest_car(car, {1, Direction::up}), 12);   // to 8 and back to 1: 5 + 7
    LLD_CHECK_EQ(nearest_car(car, {1, Direction::down}), 12);
    Car idle("I", 10, 6, 2);
    LLD_CHECK_EQ(nearest_car(idle, {2, Direction::up}), 4);  // no stops: straight there
}

LLD_TEST(ac_4_1_nearest_car_counts_zero_for_open_doors_going_the_same_way) {
    Car car("T", 10, 0, 2);
    car.add_car_stop(3);
    car.add_car_stop(7);
    for (int i = 0; i < 3; ++i) car.step();  // open at 3, going up
    LLD_CHECK_EQ(car.state(), CarState::doors_open);
    LLD_CHECK_EQ(nearest_car(car, {3, Direction::up}), 0);
    LLD_CHECK_EQ(nearest_car(car, {3, Direction::down}), 8);  // to 7 and back
}

LLD_TEST(ac_4_2_a_hall_call_goes_to_the_car_with_the_lowest_cost) {
    Building building = make(10, {0, 9});
    static_cast<void>(building.car_call(0, 9));
    building.tick();
    building.tick();  // A at 2 going up to 9; B idle at 9
    LLD_CHECK_EQ(car_of(building.hall_call(5, Direction::up)), std::size_t{0});    // 3 against 4
    LLD_CHECK_EQ(car_of(building.hall_call(5, Direction::down)), std::size_t{1});  // 11 against 4
}

LLD_TEST(ac_4_3_ties_go_to_the_nearer_car_then_the_lower_index) {
    Building far_and_near = make(10, {0, 4}, least_busy);
    LLD_CHECK_EQ(car_of(far_and_near.hall_call(5, Direction::up)), std::size_t{1});  // 0 = 0, B nearer
    Building equal = make(10, {3, 7}, least_busy);
    LLD_CHECK_EQ(car_of(equal.hall_call(5, Direction::up)), std::size_t{0});  // same cost and distance
    Building nearest = make(10, {3, 7});
    LLD_CHECK_EQ(car_of(nearest.hall_call(5, Direction::up)), std::size_t{0});
}

LLD_TEST(ac_4_4_least_busy_takes_the_car_with_fewer_stops) {
    // The same state under each rule: A at 0 with two stops up, B idle at 9.
    for (CostRule rule : {nearest_car, least_busy}) {
        Building building = make(10, {0, 9}, rule);
        static_cast<void>(building.car_call(0, 5));
        static_cast<void>(building.car_call(0, 6));
        const std::size_t chosen = car_of(building.hall_call(1, Direction::up));
        // nearest_car: A passes 1 on its way (cost 1, B costs 8).
        // least_busy: A has 2 stops, B none, so B comes all the way down.
        LLD_CHECK_EQ(chosen, rule == nearest_car ? std::size_t{0} : std::size_t{1});
    }
}

LLD_TEST(ac_4_5_least_busy_ignores_the_call) {
    Car car("T", 10, 0, 2);
    car.add_car_stop(4);
    car.add_hall_call({6, Direction::down});
    LLD_CHECK_EQ(least_busy(car, {1, Direction::up}), 2);
    LLD_CHECK_EQ(least_busy(car, {9, Direction::down}), 2);
}

// --- ac_5: the simulation ----------------------------------------------------

LLD_TEST(ac_5_1_every_accepted_request_is_served_within_a_bound) {
    for (CostRule rule : {nearest_car, least_busy}) {
        for (std::uint32_t seed : {1u, 2u, 3u}) {
            const RunResult run = random_run(seed, rule);
            LLD_CHECK(run.accepted > 200);  // the run really exercised the cars
            LLD_CHECK_EQ(run.late, 0);
            LLD_CHECK(run.worst_wait > 0);
        }
    }
}

LLD_TEST(ac_5_2_the_same_inputs_give_the_same_trace) {
    const RunResult first = random_run(42, nearest_car);
    const RunResult second = random_run(42, nearest_car);
    LLD_CHECK(first.trace == second.trace);
    LLD_CHECK(first.trace != random_run(43, nearest_car).trace);  // the trace is not trivial
}

LLD_TEST(ac_5_3_a_seeded_random_run_keeps_every_invariant) {
    for (CostRule rule : {nearest_car, least_busy}) {
        for (std::uint32_t seed : {7u, 8u, 9u, 10u}) {
            LLD_CHECK_EQ(random_run(seed, rule).violations, 0);
        }
    }
}
