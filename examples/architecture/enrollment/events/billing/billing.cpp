#include "billing.hpp"

namespace billing {

void Billing::seated(const domain::StudentSeated& event, events::Publisher& out) {
    charge(event.student, event.course, out);
}

void Billing::promoted(const domain::StudentPromoted& event, events::Publisher& out) {
    charge(event.student, event.course, out);
}

// [snippet:charge]
// Records the charge first, then announces it. With the synchronous
// dispatcher, the FeeCharged handlers run inside this publish call, before
// charge returns; with the queued one, publish only adds it to the queue.
// If a FeeCharged handler throws synchronously, the charge is already kept.
void Billing::charge(const domain::StudentId& student, const domain::CourseCode& course,
                     events::Publisher& out) {
    // {student, course, fee_} builds a FeeCharged from its three members.
    charges_.push_back({student, course, fee_});
    out.publish(charges_.back());  // a copy goes into the event
}
// [/snippet:charge]

}  // namespace billing
