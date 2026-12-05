#include "registrar.hpp"

namespace domain {

// [snippet:registrar-rules]
// Three questions in a fixed order; each refusal returns before anything
// later runs. `return {a, b};` builds the EnrollDecision from its two
// members.
EnrollDecision enroll(StudentLoad& load, Course& course) {
    // 1. Already seated or waiting here? Refuse first, before the limit,
    //    and before either aggregate is changed.
    if (course.contains(load.student())) return {EnrollStatus::already_in_course, 0};
    // 2. Under the limit? join checks and, if there is room, adds the code
    //    to the load. After this line the load may have changed while the
    //    course has not yet; that is why the caller keeps both or neither.
    // join can also say already_joined, which would mean the two
    // aggregates disagree; enrolling below brings them back in step.
    if (load.join(course.code()) == LoadResult::at_limit) return {EnrollStatus::at_course_limit, 0};

    // 3. The course does not contain the student, so it seats or waitlists.
    if (course.enroll(load.student()) == JoinResult::seated) return {EnrollStatus::seated, 0};
    // Waitlisted: they were added at the back, so the waitlist size is
    // their place, counting from 1.
    return {EnrollStatus::waitlisted, course.waitlist().size()};
}

// The course goes first, because only the course knows whether the student
// was in it. Leaving a seat or leaving the waitlist both free a place in the
// load, since waitlist places count towards the limit. If the course says
// not_in_course, the load is left alone. leave's true/false answer is not
// needed here.
LeaveResult drop(StudentLoad& load, Course& course) {
    const LeaveResult left = course.drop(load.student());
    if (left != LeaveResult::not_in_course) load.leave(course.code());
    return left;
}
// [/snippet:registrar-rules]

}  // namespace domain
