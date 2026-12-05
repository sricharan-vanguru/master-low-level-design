#include "enroll_student.hpp"

#include <string>

#include "course_name.hpp"

namespace use_cases {

// [snippet:enroll-execute]
// The enroll use case, start to finish: check the student exists, load a
// copy of the course, let the course (the entity) apply its seat and
// waitlist rules, and, if the course changed, store it and tell the
// student. Every path returns an EnrollResponse; a refusal is a status,
// not an exception. A gateway or the notifier could still throw (an
// out-of-memory error, say); nothing here catches that.
EnrollResponse EnrollStudent::execute(const EnrollRequest& request) {
    // A small local function (a lambda) that builds the response. Every
    // return below goes through it, so each response repeats the request's
    // student and course without any return having to remember to.
    // [&request] lets the lambda use `request` without copying it; that is
    // safe because the lambda is only called inside this function.
    // `position = 0` is a default argument: callers that have no waitlist
    // position just leave it out.
    const auto respond = [&request](EnrollStatus status, std::size_t position = 0) {
        return EnrollResponse{status, request.student, request.course, position};
    };
    // find returns a std::optional<Student>: empty if there is no such
    // student. `!` on an optional is true when it is empty, so an unknown
    // student is refused here, before the course is even looked up.
    if (!students_->find(request.student)) return respond(EnrollStatus::no_such_student);
    // The gateway hands back a copy of the stored course (or nothing).
    // Changing `found` does not change the stored course until save().
    std::optional<entities::Course> found = courses_->find(request.course);  // a copy
    if (!found) return respond(EnrollStatus::no_such_course);

    // `found->` reaches the Course inside the optional (it is not empty
    // here). The entity applies the rules and says what it did.
    const entities::EnrollOutcome outcome = found->enroll(request.student);  // the entity decides
    // One case per outcome. Only the first two changed the course, so only
    // they save it and send a message; the "already" cases change nothing.
    switch (outcome.kind) {
    case entities::EnrollOutcome::Kind::seated:
        // *found is the Course itself; save replaces the stored course with it.
        courses_->save(*found);  // save first: nobody is told about a change that was lost
        // course_name (a helper in course_name.hpp) gives code and title,
        // such as "CS101 Software Design".
        notifier_->notify(request.student, "you have a seat in " + course_name(*found));
        return respond(EnrollStatus::seated);
    case entities::EnrollOutcome::Kind::waitlisted:
        courses_->save(*found);
        // std::to_string turns the position number into text for the message.
        notifier_->notify(request.student, "you are number " + std::to_string(outcome.position) +
                                               " on the waitlist for " + course_name(*found));
        return respond(EnrollStatus::waitlisted, outcome.position);
    case entities::EnrollOutcome::Kind::already_seated:
        return respond(EnrollStatus::already_seated);
    case entities::EnrollOutcome::Kind::already_waitlisted:
        return respond(EnrollStatus::already_waitlisted);
    }
    // Each case above returns, so this line only satisfies the compiler,
    // which cannot be sure an enum holds one of its named values.
    return respond(EnrollStatus::no_such_course);  // not reached: every kind is handled above
}
// [/snippet:enroll-execute]

}  // namespace use_cases
