#include "gym.hpp"

#include <stdexcept>
#include <utility>

namespace gym {

std::string_view to_string(CheckIn result) noexcept {
    switch (result) {
        case CheckIn::admitted: return "admitted";
        case CheckIn::unknown_member: return "refused: unknown member";
        case CheckIn::already_inside: return "refused: already inside";
        case CheckIn::gym_full: return "refused: the gym is full";
        case CheckIn::membership_expired: return "refused: membership expired";
        case CheckIn::no_visits_left: return "refused: no visits left";
        case CheckIn::suspended: return "refused: suspended";
    }
    return "unknown result";
}

Gym::Gym(int capacity) : capacity_(capacity) {
    if (capacity <= 0) throw std::invalid_argument("capacity must be positive");
}

// [snippet:enrol]
// Adds a member, unless their ID is already taken.
bool Gym::enrol(Member member) {
    // Copy the ID out first, so nobody has to wonder whether `member` has
    // already been moved from when id() is called.
    const MemberId id = member.id();
    // try_emplace inserts the pair (id, member) only if `id` is not a key
    // yet. If the key exists it does nothing: unlike `members_[id] = ...`,
    // it never replaces the existing member. std::move(member) moves the member
    // into the map instead of copying it. try_emplace returns a pair:
    // .first points at the entry, .second is true only if it inserted.
    return members_.try_emplace(id, std::move(member)).second;
}
// [/snippet:enrol]

namespace {

CheckIn from_admission(Admission admission) noexcept {
    switch (admission) {
        case Admission::admitted: return CheckIn::admitted;
        case Admission::membership_expired: return CheckIn::membership_expired;
        case Admission::no_visits_left: return CheckIn::no_visits_left;
        case Admission::suspended: return CheckIn::suspended;
    }
    return CheckIn::suspended;  // not reached
}

}  // namespace

// [snippet:check-in]
// Lets a member in, or returns the reason they are refused. Order: find the
// member, apply the gym's two rules, then tell the member to admit itself.
CheckIn Gym::check_in(MemberId id, Day today) {
    // A pointer into members_, or nullptr if nobody has this ID.
    Member* member = find_enrolled(id);
    if (member == nullptr) return CheckIn::unknown_member;
    // The gym's own rules first: they need nothing from the member. Checking
    // them before admit() matters: admit() uses a visit, so a member must
    // not be asked until the gym knows it can take them.
    if (inside_.contains(id)) return CheckIn::already_inside;
    if (people_inside() >= capacity_) return CheckIn::gym_full;

    // Then tell the member to admit itself. Nothing has changed yet, so a
    // refusal leaves everything as it was.
    // `member->admit(today)` calls admit on the Member the pointer points
    // at: `->` is `.` for a pointer. The Member applies its own rules.
    const Admission admission = member->admit(today);
    // Only an admitted member is counted inside. Whatever the answer, it is
    // turned from the member's Admission into the desk's CheckIn by
    // from_admission, a small switch earlier in this file.
    // If insert() ran out of memory, the visit would be used but the member
    // not marked inside; the example accepts that rare case.
    if (admission == Admission::admitted) inside_.insert(id);
    return from_admission(admission);
}
// [/snippet:check-in]

bool Gym::check_out(MemberId id) { return inside_.erase(id) == 1; }

bool Gym::suspend(MemberId id) {
    Member* member = find_enrolled(id);
    if (member == nullptr) return false;
    member->suspend();
    return true;
}

bool Gym::reinstate(MemberId id) {
    Member* member = find_enrolled(id);
    if (member == nullptr) return false;
    member->reinstate();
    return true;
}

bool Gym::renew(MemberId id, Membership membership) {
    Member* member = find_enrolled(id);
    if (member == nullptr) return false;
    member->renew(membership);
    return true;
}

const Member* Gym::find(MemberId id) const {
    const auto found = members_.find(id);
    return found == members_.end() ? nullptr : &found->second;
}

Member* Gym::find_enrolled(MemberId id) {
    const auto found = members_.find(id);
    return found == members_.end() ? nullptr : &found->second;
}

}  // namespace gym
