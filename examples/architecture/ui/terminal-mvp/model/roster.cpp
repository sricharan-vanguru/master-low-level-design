#include "roster.hpp"

namespace model {

// [snippet:roster-rules]
// Asks the course to enroll the student, then tells every listener if
// that changed the course. Both `seated` and `waitlisted` add the student
// somewhere, so both announce; only `already_in_course` changed nothing.
// The listeners run inside emit(), before enroll returns, so a screen has
// already redrawn by the time the caller sees the result.
domain::JoinResult Roster::enroll(const domain::StudentId& student) {
    const domain::JoinResult result = course_.enroll(student);
    // take_events() hands back the events the course recorded and empties
    // its list. The result is thrown away on purpose: nothing here sends
    // them, and emptying the list stops it growing forever.
    course_.take_events();  // this example shows the course; it does not publish events
    if (result != domain::JoinResult::already_in_course) changed_.emit();
    return result;
}

// The same shape for drop: leaving a seat (which may promote the next
// student in line) or leaving the waitlist both change the course;
// `not_in_course` changes nothing, so no listener is called.
domain::LeaveResult Roster::drop(const domain::StudentId& student) {
    const domain::LeaveResult result = course_.drop(student);
    course_.take_events();  // discard the recorded events, as in enroll
    if (result != domain::LeaveResult::not_in_course) changed_.emit();
    return result;
}
// [/snippet:roster-rules]

}  // namespace model
