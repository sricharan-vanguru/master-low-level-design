#pragma once

#include <cstddef>
#include <set>
#include <utility>

#include "ids.hpp"

namespace domain {

// [snippet:student-load]
// The answers StudentLoad::join can give; none of them is an exception.
enum class LoadResult { joined, already_joined, at_limit };

// A second aggregate root: one student's course load. Its invariant is
// the registrar's limit, courses().size() <= max_courses, counting
// waitlists as well as seats. Courses are named by code only.
class StudentLoad {
public:
    // The registrar's limit, one number shared by every load (static) and
    // fixed at compile time (constexpr). std::size_t so it compares with
    // courses().size() without a cast.
    static constexpr std::size_t max_courses = 3;

    // A new load starts with no courses. `explicit` stops a StudentId from
    // turning into a StudentLoad by accident where a load is expected.
    explicit StudentLoad(StudentId student) : student_{std::move(student)} {}

    const StudentId& student() const { return student_; }
    const std::set<CourseCode>& courses() const { return courses_; }

    // Adds the course to the load. Checks in this order: a course already
    // in the load gives already_joined (and is not counted twice); a full
    // load gives at_limit; only then is the code added. Refusals change
    // nothing.
    LoadResult join(const CourseCode& course);
    bool leave(const CourseCode& course);  // false if the course was not in the load

private:
    StudentId student_;
    // A std::set keeps each code once and in sorted order (it uses the
    // CourseCode operator<=>), which is why "load S3" lists codes A to Z.
    std::set<CourseCode> courses_;
};
// [/snippet:student-load]

}  // namespace domain
