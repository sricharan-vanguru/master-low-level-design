#pragma once

#include <span>
#include <string>
#include <vector>

#include "membership.hpp"

namespace gym {

// [snippet:member-id]
struct MemberId {
    int value;
    friend auto operator<=>(const MemberId&, const MemberId&) = default;
};
// [/snippet:member-id]

// [snippet:member]
enum class Admission { admitted, membership_expired, no_visits_left, suspended };

// One person who belongs to the gym. Identity is the ID; everything else can
// change. Owns the rules about this member: suspension, and whether their
// membership lets them in today.
class Member {
public:
    Member(MemberId id, std::string name, Membership membership);

    [[nodiscard]] MemberId id() const noexcept { return id_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] const Membership& membership() const noexcept { return membership_; }
    [[nodiscard]] bool is_suspended() const noexcept { return suspended_; }

    // Decides whether this member may come in today. If so, uses a visit
    // and records the day; otherwise changes nothing.
    [[nodiscard]] Admission admit(Day today);

    void suspend() noexcept { suspended_ = true; }
    void reinstate() noexcept { suspended_ = false; }
    void renew(Membership membership) noexcept { membership_ = membership; }

    // Number of recorded visits from `first` to `last`, inclusive.
    [[nodiscard]] int visits_between(Day first, Day last) const;
    // Every admitted day, oldest first. The view is valid until the next
    // call to admit().
    [[nodiscard]] std::span<const Day> visit_days() const noexcept { return visit_days_; }

private:
    MemberId id_;
    std::string name_;
    Membership membership_;
    bool suspended_ = false;
    std::vector<Day> visit_days_;  // in the order admitted, so never decreasing
};
// [/snippet:member]

}  // namespace gym
