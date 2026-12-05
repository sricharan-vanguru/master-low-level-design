#pragma once

#include <vector>

#include "event.hpp"

namespace billing {

// [snippet:billing]
// Charges the course fee whenever a student gets a seat, and announces
// the charge. It knows the course's events, not the course.
// Each handler takes the event and the Publisher of the dispatcher that
// called it, so billing can announce FeeCharged without knowing which
// dispatcher that is.
class Billing {
public:
    explicit Billing(int fee) : fee_{fee} {}

    // Both charge the fee: a seat taken directly and a seat taken by
    // promotion from the waitlist cost the same. A waitlist place costs
    // nothing, so there is no handler for StudentWaitlisted.
    void seated(const domain::StudentSeated& event, events::Publisher& out);
    void promoted(const domain::StudentPromoted& event, events::Publisher& out);

    const std::vector<FeeCharged>& charges() const { return charges_; }

private:
    void charge(const domain::StudentId& student, const domain::CourseCode& course,
                events::Publisher& out);

    int fee_;
    std::vector<FeeCharged> charges_;  // every charge made, oldest first
};
// [/snippet:billing]

}  // namespace billing
