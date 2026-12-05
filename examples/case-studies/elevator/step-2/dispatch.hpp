#pragma once

// CS-12 step 1: the rules a building can use to choose a car for a hall
// call. A rule only scores one car; Building::choose_car scores every car
// and takes the lowest score, breaking ties the same way for every rule.

#include "car.hpp"

namespace lift {

// [snippet:cost-rule]
// Why a plain function type, and not a Strategy class or std::function:
// the curriculum asks for more than one dispatch rule, chosen when the
// building is set up, so the rule must be a parameter. But a rule is one
// question ("how costly is it for this car to take this call?") with no
// memory of its own, so a pointer to a function is enough. A Strategy
// interface would add a class per rule and the question of who owns the
// rule object; std::function would allow rules that capture state, which
// none of these needs. If a later rule needs state (say, traffic learned
// over a day), std::function or an interface is the next step.
//
// `noexcept` is part of the type: only functions that promise not to throw
// fit, so choosing a car can never fail half-way through a change.
// Lower is better. The score must not depend on anything but the car and
// the call, so the same building state always gives the same choice.
using CostRule = int (*)(const Car& car, HallCall call) noexcept;

// Floors the car would travel before it reaches the call, following its
// collective control route (an estimate: see dispatch.cpp).
[[nodiscard]] int nearest_car(const Car& car, HallCall call) noexcept;

// How many stops the car still has, wherever they are: spreads the work,
// at the price of sometimes sending a far car past a near one.
[[nodiscard]] int least_busy(const Car& car, HallCall call) noexcept;
// [/snippet:cost-rule]

}  // namespace lift
