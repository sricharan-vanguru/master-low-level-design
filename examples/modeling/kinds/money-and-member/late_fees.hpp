// MOD-02 example: a domain service that charges late fees.
//
// Ownership: LateFeeService holds its schedule by value and refers to no
// other object between calls. Thread safety: charge_late_return() changes
// the Member passed in; the service itself is immutable.
#pragma once

#include "member.hpp"
#include "money.hpp"

namespace lld::kinds {

// [snippet:service]
// The library's fee rules. A value object: the same numbers are the same
// schedule.
struct FeeSchedule {
    Money per_day = Money::cents(25);
    Money cap = Money::cents(1'000);
    int grace_days = 2;  // no fee for returns up to this many days late
};

// A domain service: an operation that belongs to the library's rules, not
// to any one member or value. It has no state of its own apart from its
// configuration.
class LateFeeService {
public:
    // Keeps its own copy of the schedule. `explicit` stops a FeeSchedule
    // from silently turning into a LateFeeService.
    explicit LateFeeService(FeeSchedule schedule) noexcept : schedule_(schedule) {}

    // A query: the fee for returning `days_late` days after the due day.
    // Days within the grace period are free, each later day costs per_day,
    // and the total never exceeds cap. A day count of 0 or less (on time or
    // early) costs $0.
    [[nodiscard]] Money fee_for(int days_late) const noexcept;

    // Charges member the fee for a return days_late days after the due day.
    // Returns the amount charged (possibly $0).
    // `Member&` is a reference to the caller's member, so the charge changes
    // that member. The service uses it only during the call and keeps no
    // pointer or reference to it afterwards.
    Money charge_late_return(Member& member, int days_late) const;

private:
    FeeSchedule schedule_;
};
// [/snippet:service]

}  // namespace lld::kinds
