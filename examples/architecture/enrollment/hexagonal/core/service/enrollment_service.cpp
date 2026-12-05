#include "enrollment_service.hpp"

#include <utility>

namespace core {

namespace {

std::string course_name(const domain::Course& course) {
    return course.code() + ' ' + course.title();
}

template <typename Ids>
std::vector<StudentLine> lines_for(const Ids& ids, const StudentRegister& students) {
    std::vector<StudentLine> lines;
    for (const domain::StudentId& id : ids) {
        // Every id in a course was registered, and students are never removed.
        const std::optional<domain::Student> student = students.find(id);
        lines.push_back({id, student ? student->name : std::string{"(unknown)"}});
    }
    return lines;
}

}  // namespace

AddCourseResult EnrollmentService::add_course(const std::string& code, int capacity,
                                              const std::string& title) {
    if (!domain::Course::is_valid_capacity(capacity)) return AddCourseResult::invalid_capacity;
    return courses_->add(domain::Course{code, title, capacity}) ? AddCourseResult::added
                                                                : AddCourseResult::already_exists;
}

AddStudentResult EnrollmentService::add_student(const std::string& id, const std::string& name) {
    return students_->add(domain::Student{id, name}) ? AddStudentResult::added
                                                     : AddStudentResult::already_exists;
}

// [snippet:enroll]
// One use case: enroll `student` in `course`. The shape is "ask, let the
// domain decide, keep, tell":
//   ask:    look up the student and the course through the driven ports;
//   decide: the course copy applies the seat and waitlist rules;
//   keep:   save the changed copy back through the CourseStore port;
//   tell:   send the student a message through the Notifier port.
// A refusal returns at once with a status, before anything is saved or
// sent. If an adapter throws (a save that fails, say), the exception
// leaves this function; nothing here catches it.
EnrollResult EnrollmentService::enroll(const std::string& student, const std::string& course) {
    // find returns an optional Student; `!` is true when it is empty. The
    // student record itself is not needed, only the fact that it exists.
    // `return {EnrollStatus::no_such_student, 0};` builds an EnrollResult
    // from its two fields, in order: status, then position.
    if (!students_->find(student)) return {EnrollStatus::no_such_student, 0};
    // A copy of the stored course, owned by this function. Changing it
    // does not change the store until save is called.
    std::optional<domain::Course> found = courses_->find(course);  // a copy
    if (!found) return {EnrollStatus::no_such_course, 0};

    // `found->` reaches the Course inside the optional. The domain, not
    // the service, decides between a seat, the waitlist, or a refusal.
    const domain::EnrollOutcome outcome = found->enroll(student);  // the domain decides
    // Translate the domain's answer into the driving port's answer, and
    // do the saving and telling only for the two answers that changed
    // the course. Each case ends in `return`, so no case falls through.
    switch (outcome.kind) {
    case domain::EnrollOutcome::Kind::seated:
        // `*found` is the changed Course itself. course_name, a helper
        // above, gives "<code> <title>", such as "CS101 Software Design".
        courses_->save(*found);  // save first: nobody is told about a change that was lost
        notifier_->notify(student, "you have a seat in " + course_name(*found));
        return {EnrollStatus::seated, 0};
    case domain::EnrollOutcome::Kind::waitlisted:
        courses_->save(*found);
        // std::to_string turns the number into text, such as "1".
        notifier_->notify(student, "you are number " + std::to_string(outcome.position) +
                                       " on the waitlist for " + course_name(*found));
        return {EnrollStatus::waitlisted, outcome.position};
    case domain::EnrollOutcome::Kind::already_seated:  // nothing changed, nothing to save
        return {EnrollStatus::already_seated, 0};
    case domain::EnrollOutcome::Kind::already_waitlisted:
        return {EnrollStatus::already_waitlisted, 0};
    }
    return {EnrollStatus::no_such_course, 0};  // not reached: every kind is handled above
}
// `found`, the copy, is destroyed when the function returns, on every
// path. The store keeps its own course, which save replaced if the
// enrollment changed it.
// [/snippet:enroll]

DropResult EnrollmentService::drop(const std::string& student, const std::string& course) {
    std::optional<domain::Course> found = courses_->find(course);
    if (!found) return {DropStatus::no_such_course, std::nullopt};

    domain::DropOutcome outcome = found->drop(student);
    switch (outcome.kind) {
    case domain::DropOutcome::Kind::left_seat:
        courses_->save(*found);
        if (outcome.promoted) {
            notifier_->notify(*outcome.promoted,
                              "a seat opened; you are enrolled in " + course_name(*found));
        }
        return {DropStatus::left_seat, std::move(outcome.promoted)};
    case domain::DropOutcome::Kind::left_waitlist:
        courses_->save(*found);
        return {DropStatus::left_waitlist, std::nullopt};
    case domain::DropOutcome::Kind::not_in_course:
        return {DropStatus::not_in_course, std::nullopt};
    }
    return {DropStatus::not_in_course, std::nullopt};  // not reached
}

std::optional<CourseReport> EnrollmentService::report(const std::string& course) const {
    const std::optional<domain::Course> found = courses_->find(course);
    if (!found) return std::nullopt;
    return CourseReport{found->code(), found->title(), found->capacity(),
                        lines_for(found->seated(), *students_),
                        lines_for(found->waitlist(), *students_)};
}

}  // namespace core
