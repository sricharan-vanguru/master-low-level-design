// MOD-04 example: aggregation and dependency.
//
// Ownership: a Department lists courses it does not own (aggregation); every
// listed Course must outlive the Department. Thread safety: none.
#pragma once

#include "course.hpp"

#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace lld::relationships {

// [snippet:department]
// A department, such as "Computing", that publishes a timetable of the
// courses it lists. It shows the two weakest relationships:
//   - aggregation: it keeps pointers to courses it does not own, so every
//     listed course must outlive the department;
//   - dependency: it uses an output stream during one call and keeps nothing.
class Department {
public:
    // explicit: a plain string cannot silently turn into a Department.
    explicit Department(std::string name) : name_(std::move(name)) {}

    // Aggregation: the department groups courses, but they are created,
    // stored, and destroyed elsewhere. A course could be listed by two
    // departments, or by none.
    // `&course` is the address of the caller's Course: the department stores
    // where the course is, not a copy of it. Nothing stops the same course
    // being listed twice; this example does not check.
    void list(const Course& course) { courses_.push_back(&course); }
    [[nodiscard]] std::size_t course_count() const noexcept { return courses_.size(); }

    // Dependency: the department uses an output stream for the length of
    // this call, and keeps nothing.
    // Writes a heading, then one line per session of each listed course, in
    // the order the courses were listed, for example
    // "  Mon 9:00 CS101 in B12 (R. Patel)". Taking std::ostream& means the
    // caller chooses where the text goes: std::cout, or a string stream in
    // a test.
    void print_timetable(std::ostream& out) const;

private:
    std::string name_;
    std::vector<const Course*> courses_;  // never null; not owned
};
// [/snippet:department]

}  // namespace lld::relationships
