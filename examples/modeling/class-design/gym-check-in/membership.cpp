#include "membership.hpp"

#include <stdexcept>

namespace gym {

Membership Membership::unlimited_until(Day last_day) {
    return Membership(last_day, std::nullopt);
}

Membership Membership::visit_pass(int visits, Day last_day) {
    if (visits <= 0) throw std::invalid_argument("a visit pass needs at least one visit");
    return Membership(last_day, visits);
}

// [snippet:membership-impl]
// Two rules, checked in order. First the date: a membership is valid on its
// last day, so only a day after it is refused. Then the visits.
bool Membership::allows_visit(Day today) const noexcept {
    if (today > last_day_) return false;
    // `!visits_left_` is true when the optional is empty, which means
    // unlimited, so the visit is allowed. Otherwise `||` goes on to the
    // right side, where *visits_left_ reads the number inside the optional
    // (safe, because it is not empty there), and a pass needs at least one.
    return !visits_left_ || *visits_left_ > 0;
}

// Ask first, then change: the precondition is checked by calling the query
// above, so the two can never disagree.
void Membership::use_visit(Day today) {
    if (!allows_visit(today)) throw std::logic_error("membership does not allow a visit");
    // Only a pass holds a number. `if (visits_left_)` is true when the
    // optional holds one; `--*visits_left_` then takes one off the number
    // inside it. An unlimited membership (empty optional) has nothing to
    // count, so it is left alone.
    if (visits_left_) --*visits_left_;
}
// [/snippet:membership-impl]

}  // namespace gym
