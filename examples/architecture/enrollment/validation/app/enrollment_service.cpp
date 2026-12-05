#include "enrollment_service.hpp"

#include <utility>

#include "registrar.hpp"

namespace app {

// try_emplace(key, args) builds StudentLoad{student} in the map only if
// the key is not there yet; for a known student it does nothing.
void EnrollmentService::add_student(const domain::StudentId& student) {
    loads_.try_emplace(student, student);
}

// [snippet:create]
// Called with a command the boundary has already checked: a well-formed
// code, a title of at most 60 bytes, and a capacity of at least 1. The
// one question left needs the stored courses: is the code free?
api::Reply EnrollmentService::create_course(const boundary::CreateCourse& command) {
    // Semantic: whether the code is free depends on what is stored.
    // count is 1 if the map has the key and 0 if not. Checking first means
    // an existing course is reported as refused, not silently kept.
    if (courses_.count(command.code) != 0) return api::refused("course_exists");
    // The constructor enforces capacity >= 1 whoever calls it; a command
    // that skipped the boundary makes it throw std::invalid_argument.
    // The Course is built first, from copies of the command's fields; if
    // that throws, nothing is added, and the exception goes up to answer
    // (in handler.hpp), which replies internal_error. Otherwise emplace
    // moves the new Course into the map under its code.
    courses_.emplace(command.code, domain::Course{command.code, command.title, command.capacity});
    return api::created();
}
// [/snippet:create]

// [snippet:enroll]
// The ids in the command are well formed; whether they name anything is
// a semantic question, answered from the maps. Then the domain decides,
// and its answer is translated into the contract's words. A refusal
// leaves both maps exactly as they were.
api::Reply EnrollmentService::enroll(const boundary::Enroll& command) {
    // find gives an iterator to the map entry (its ->second is the
    // value), or end() when the key is not stored. The course is looked
    // up first, so a request naming two unknown things gets "course".
    const auto course = courses_.find(command.course);
    if (course == courses_.end()) return api::not_found("course");
    const auto load = loads_.find(command.student);
    if (load == loads_.end()) return api::not_found("student");

    // The domain decides, on copies, as on the DDD page; both are kept
    // only if something changed.
    // Copies of the stored values. domain::enroll changes the objects it
    // is given, so it is handed these copies, not the stored originals.
    domain::Course next_course = course->second;
    domain::StudentLoad next_load = load->second;
    const domain::EnrollDecision decision = domain::enroll(next_load, next_course);
    // The two refusals return here; the copies are thrown away when the
    // function ends, so nothing stored changes. seated and waitlisted
    // fall through to `break` and go on to keep the changes. Listing
    // every case lets the compiler warn if a new status is added.
    switch (decision.status) {
        case domain::EnrollStatus::already_in_course: return api::refused("already_in_course");
        case domain::EnrollStatus::at_course_limit: return api::refused("at_course_limit");
        case domain::EnrollStatus::seated:
        case domain::EnrollStatus::waitlisted: break;
    }
    next_course.take_events();  // this example publishes no events
    // Keep both changes. std::move lets each stored value take over the
    // copy's contents (its lists) instead of copying them again; the
    // copies are not used after this. Moving standard strings and
    // containers does not throw, so the course and the load change together.
    course->second = std::move(next_course);
    load->second = std::move(next_load);
    // `?:` picks the word: "seated" if the status is seated, else "waitlisted".
    return api::ok(decision.status == domain::EnrollStatus::seated ? "seated" : "waitlisted");
}
// [/snippet:enroll]

}  // namespace app
