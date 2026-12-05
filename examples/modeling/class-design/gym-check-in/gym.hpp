#pragma once

#include <map>
#include <set>
#include <string_view>

#include "member.hpp"
#include "membership.hpp"

namespace gym {

// [snippet:gym]
// Every answer the front desk can get from check_in: one way in, and one
// value for each reason a person is turned away, so the desk can show it.
enum class CheckIn {
    admitted,
    unknown_member,
    already_inside,
    gym_full,
    membership_expired,
    no_visits_left,
    suspended,
};

// The text the desk shows for a result, such as "refused: the gym is full".
// A free function, not a member, because an enum cannot have member
// functions. std::string_view is a read-only view of text; here it points at
// fixed text built into the program, so it never dangles.
[[nodiscard]] std::string_view to_string(CheckIn result) noexcept;

// The front desk's view of the gym: who is enrolled and who is inside.
// Owns the rules about the building (capacity, one entry per person) and
// asks each Member about the rules that belong to the member.
class Gym {
public:
    // `capacity` is the most people allowed inside at once.
    // Throws std::invalid_argument unless capacity > 0. `explicit` stops a
    // plain int from silently turning into a Gym, for example when 50 is
    // passed to a function that expects a Gym.
    explicit Gym(int capacity);

    // Takes the member by value and keeps it (a sink parameter).
    // Returns false, and changes nothing, if the ID is already enrolled.
    bool enrol(Member member);

    // Lets the member in, or says why not. The gym's own rules (known
    // member, not already inside, room left) are checked first; then the
    // member is told to admit itself. A refusal changes nothing.
    // [[nodiscard]]: ignoring the answer would always be a mistake.
    [[nodiscard]] CheckIn check_in(MemberId id, Day today);
    // Returns false if the member was not inside.
    bool check_out(MemberId id);

    // Staff actions. Each returns false if the ID is not enrolled.
    bool suspend(MemberId id);
    bool reinstate(MemberId id);
    bool renew(MemberId id, Membership membership);

    [[nodiscard]] int people_inside() const noexcept { return static_cast<int>(inside_.size()); }
    // nullptr if not enrolled. Read-only, so callers cannot admit a member
    // without going through check_in(). The pointer stays valid until this
    // gym is destroyed, assigned to, or moved from.
    [[nodiscard]] const Member* find(MemberId id) const;

private:
    // Like find, but returns a pointer that can change the member, for the
    // gym's own commands. Private, so only Gym can change a member.
    Member* find_enrolled(MemberId id);

    int capacity_;
    // The gym owns every Member by value, sorted by ID. std::map can sort by
    // MemberId because MemberId has a defaulted operator<=>, which gives `<`.
    std::map<MemberId, Member> members_;  // owned, by ID
    // A set holds each ID at most once, which is the "one entry per person"
    // rule; its size is the number of people inside.
    std::set<MemberId> inside_;           // IDs of members now inside
};
// [/snippet:gym]

}  // namespace gym
