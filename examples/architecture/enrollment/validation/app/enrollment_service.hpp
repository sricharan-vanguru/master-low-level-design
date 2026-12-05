#pragma once

#include <map>

#include "contract.hpp"
#include "course.hpp"
#include "requests.hpp"
#include "student_load.hpp"

namespace app {

// [snippet:service]
// The application: takes checked commands and answers the questions that
// need stored data (does it exist? is it taken?), then lets the domain
// decide the rest. It never sees request text.
// It owns every course and every student's load, by value, in two maps.
// Its functions take boundary commands, never request text, so the ids
// they get are always well formed (they are domain values). In this
// program only the boundary builds commands, but CreateCourse is a plain
// struct that any code could fill in, so the Course constructor checks again.
class EnrollmentService {
public:
    // Registers a student with no courses yet. Adding one twice changes
    // nothing. This stands in for a real student store.
    void add_student(const domain::StudentId& student);

    // Semantic checks, which need stored data. create_course: refused if
    // the code is taken, created otherwise. enroll: not_found for an
    // unknown course or student; then the domain decides between seated,
    // waitlisted, and two refusals. Neither returns invalid_request: a
    // command that got here has already passed every syntactic check.
    api::Reply create_course(const boundary::CreateCourse& command);
    api::Reply enroll(const boundary::Enroll& command);

private:
    // std::map keeps its keys sorted, using the ids' <=> comparison.
    std::map<domain::CourseCode, domain::Course> courses_;
    std::map<domain::StudentId, domain::StudentLoad> loads_;  // a student's courses, and limit
};
// [/snippet:service]

}  // namespace app
