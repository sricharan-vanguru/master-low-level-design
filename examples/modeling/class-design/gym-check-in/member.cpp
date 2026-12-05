#include "member.hpp"

#include <algorithm>
#include <utility>

namespace gym {

// [snippet:member-ctor]
// Builds a member from an ID, a name, and a membership. `name` is a "sink"
// parameter: the member keeps it, so it is taken by value and then moved
// into the data member. std::move(name) hands over the string's contents
// instead of copying them again; `name` itself is not used afterwards.
// The ID and the membership are small, so they are simply copied.
Member::Member(MemberId id, std::string name, Membership membership)
    : id_(id), name_(std::move(name)), membership_(membership) {}
// [/snippet:member-ctor]

// [snippet:admit]
// Decides whether this member may come in on `today`, and if so, records the
// visit. Returns the reason as an Admission. It never throws for a refusal:
// being refused is an ordinary outcome, not a bug.
Admission Member::admit(Day today) {
    // Check everything first, so that a refusal changes nothing. Each check
    // leaves at once with `return`, so a line below it runs only when every
    // earlier check passed.
    if (suspended_) return Admission::suspended;
    // The date is checked here as well as inside allows_visit only to tell
    // "expired" apart from "no visits left": allows_visit just says no.
    if (today > membership_.last_day()) return Admission::membership_expired;
    // The date is fine, so a "no" from allows_visit must mean the pass is
    // used up.
    if (!membership_.allows_visit(today)) return Admission::no_visits_left;

    // Every check passed. use_visit cannot throw here, because its own
    // precondition, allows_visit(today), was just checked.
    membership_.use_visit(today);
    // Record the day at the end of the list. Callers check members in in
    // date order (nothing here enforces it), so the list reads oldest first.
    visit_days_.push_back(today);
    return Admission::admitted;
}
// [/snippet:admit]

int Member::visits_between(Day first, Day last) const {
    return static_cast<int>(std::count_if(visit_days_.begin(), visit_days_.end(),
                                          [&](Day day) { return first <= day && day <= last; }));
}

}  // namespace gym
