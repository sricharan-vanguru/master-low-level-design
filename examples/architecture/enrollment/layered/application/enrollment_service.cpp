#include "enrollment_service.hpp"

#include <utility>

#include "course.hpp"
#include "mail_outbox.hpp"
#include "memory_store.hpp"

namespace application {

namespace {

std::string course_name(const domain::Course& course) {
    return course.code() + ' ' + course.title();
}

template <typename Ids>
std::vector<StudentLine> lines_for(const Ids& ids, const infrastructure::MemoryStore& store) {
    std::vector<StudentLine> lines;
    for (const domain::StudentId& id : ids) {
        // Every id in a course was registered, and students are never removed.
        const domain::Student* student = store.find_student(id);
        lines.push_back({id, student != nullptr ? student->name : std::string{"(unknown)"}});
    }
    return lines;
}

}  // namespace

EnrollmentService::EnrollmentService(infrastructure::MemoryStore& store,
                                     infrastructure::MailOutbox& mail)
    : store_{&store}, mail_{&mail} {}

AddCourseResult EnrollmentService::add_course(const std::string& code, int capacity,
                                              const std::string& title) {
    if (!domain::Course::is_valid_capacity(capacity)) return AddCourseResult::invalid_capacity;
    return store_->add_course(domain::Course{code, title, capacity}) ? AddCourseResult::added
                                                                     : AddCourseResult::already_exists;
}

AddStudentResult EnrollmentService::add_student(const std::string& id, const std::string& name) {
    return store_->add_student(domain::Student{id, name}) ? AddStudentResult::added
                                                          : AddStudentResult::already_exists;
}

// [snippet:enroll]
// The enroll use case, in three steps: find what is needed in the store,
// let the Course apply its rule, then act on the outcome (send mail and
// translate the domain outcome into an application result). There is no
// seat counting here; that rule lives only in domain::Course::enroll.
EnrollResult EnrollmentService::enroll(const std::string& student, const std::string& course) {
    // 1. Find. Unknown student or course: refuse before anything changes.
    if (store_->find_student(student) == nullptr) return {EnrollStatus::no_such_student, 0};
    // A pointer to the Course inside the store, not a copy: the enroll call
    // below changes the stored course itself.
    domain::Course* found = store_->find_course(course);
    if (found == nullptr) return {EnrollStatus::no_such_course, 0};

    // 2. Decide. The domain changes the course (or refuses) and reports which.
    const domain::EnrollOutcome outcome = found->enroll(student);  // the domain decides
    // 3. Act. Only the two "got a place" outcomes send mail. Each case maps a
    // domain Kind to the matching application EnrollStatus and returns.
    switch (outcome.kind) {
    case domain::EnrollOutcome::Kind::seated:
        // *found turns the pointer back into the Course it points to.
        mail_->send(student, "you have a seat in " + course_name(*found));
        return {EnrollStatus::seated, 0};
    case domain::EnrollOutcome::Kind::waitlisted:
        mail_->send(student, "you are number " + std::to_string(outcome.position) +
                                 " on the waitlist for " + course_name(*found));
        return {EnrollStatus::waitlisted, outcome.position};
    case domain::EnrollOutcome::Kind::already_seated:
        return {EnrollStatus::already_seated, 0};
    case domain::EnrollOutcome::Kind::already_waitlisted:
        return {EnrollStatus::already_waitlisted, 0};
    }
    // Every case above returns, so control only gets here if outcome.kind held
    // a value outside the enum. The line keeps the compiler from warning that
    // the function might end without returning a value.
    return {EnrollStatus::no_such_course, 0};  // not reached: every kind is handled above
}
// [/snippet:enroll]

DropResult EnrollmentService::drop(const std::string& student, const std::string& course) {
    domain::Course* found = store_->find_course(course);
    if (found == nullptr) return {DropStatus::no_such_course, std::nullopt};

    domain::DropOutcome outcome = found->drop(student);
    switch (outcome.kind) {
    case domain::DropOutcome::Kind::left_seat:
        if (outcome.promoted) {
            mail_->send(*outcome.promoted,
                        "a seat opened; you are enrolled in " + course_name(*found));
        }
        return {DropStatus::left_seat, std::move(outcome.promoted)};
    case domain::DropOutcome::Kind::left_waitlist:
        return {DropStatus::left_waitlist, std::nullopt};
    case domain::DropOutcome::Kind::not_in_course:
        return {DropStatus::not_in_course, std::nullopt};
    }
    return {DropStatus::not_in_course, std::nullopt};  // not reached
}

std::optional<CourseReport> EnrollmentService::report(const std::string& course) const {
    const domain::Course* found = std::as_const(*store_).find_course(course);
    if (found == nullptr) return std::nullopt;
    return CourseReport{found->code(), found->title(), found->capacity(),
                        lines_for(found->seated(), *store_), lines_for(found->waitlist(), *store_)};
}

}  // namespace application
