#pragma once

#include <optional>

namespace gym {

// Days are counted from an arbitrary start, to keep the example small. Real
// code would use std::chrono::sys_days.
using Day = int;

// [snippet:membership]
// What a member has paid for: valid until a last day, and either unlimited
// or limited to a number of visits. Owns the rule "may this membership be
// used today?", so no other class needs to know how a membership works.
class Membership {
public:
    // The two ways to create a Membership. They are "named constructors":
    // `static` member functions, called on the class itself, as in
    // Membership::unlimited_until(30), with no object needed first. Each name
    // says which kind of membership you get, which a plain constructor with
    // a magic "-1 visits means unlimited" argument could not.
    //
    // As many visits as the member likes, up to and including `last_day`.
    [[nodiscard]] static Membership unlimited_until(Day last_day);
    // A pass for `visits` visits, usable up to and including `last_day`.
    // Throws std::invalid_argument unless visits > 0, so a pass with zero
    // (or a negative number of) visits can never exist.
    [[nodiscard]] static Membership visit_pass(int visits, Day last_day);

    // A query: may this membership be used on `today`? True when today is
    // not after the last day and, for a pass, at least one visit is left.
    // `const` means it changes nothing, so asking twice is safe. `noexcept`
    // promises it never throws.
    [[nodiscard]] bool allows_visit(Day today) const noexcept;
    // A command: uses one visit (none for an unlimited membership).
    // Throws std::logic_error unless allows_visit(today): a caller that uses
    // a visit without asking first has a bug, and the exception reports it.
    void use_visit(Day today);

    [[nodiscard]] Day last_day() const noexcept { return last_day_; }
    // How many visits are left on a pass; std::nullopt (an empty optional)
    // means unlimited, so "no limit" is not a fake number such as -1.
    [[nodiscard]] std::optional<int> visits_left() const noexcept { return visits_left_; }

private:
    // The real constructor is private, so code outside the class can only
    // use the two named functions above, and both of them build a valid
    // membership. The part after the colon copies each argument into its
    // data member.
    Membership(Day last_day, std::optional<int> visits_left) noexcept
        : last_day_(last_day), visits_left_(visits_left) {}

    Day last_day_;                    // the last day the membership can be used
    std::optional<int> visits_left_;  // std::nullopt: unlimited
};
// [/snippet:membership]

}  // namespace gym
