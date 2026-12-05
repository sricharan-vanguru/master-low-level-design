#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace enrollment {

using StudentId = std::string;
using CourseCode = std::string;

struct EnrollOutcome {
    enum class Kind { seated, waitlisted, already_seated, already_waitlisted };
    Kind kind = Kind::seated;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

struct DropOutcome {
    enum class Kind { left_seat, left_waitlist, not_in_course };
    Kind kind = Kind::not_in_course;
    std::optional<StudentId> promoted;  // who took the freed seat, if anyone
};

// [snippet:course]
// Private to the enrollment module: no header outside src/ includes
// this one, and no other module can see src/. The rules are the same
// as the layered version's domain::Course.
class Course {
public:
    static bool is_valid_capacity(int capacity) { return capacity >= 1; }

    // Throws std::invalid_argument unless is_valid_capacity(capacity).
    Course(CourseCode code, std::string title, int capacity);

    EnrollOutcome enroll(const StudentId& student);
    DropOutcome drop(const StudentId& student);

    const CourseCode& code() const { return code_; }
    const std::string& title() const { return title_; }
    int capacity() const { return capacity_; }
    const std::vector<StudentId>& seated() const { return seated_; }
    const std::deque<StudentId>& waitlist() const { return waitlist_; }

private:
    CourseCode code_;
    std::string title_;
    int capacity_;
    std::vector<StudentId> seated_;   // in enrollment order; size() <= capacity_
    std::deque<StudentId> waitlist_;  // first in line first; empty while seats are free
};
// [/snippet:course]

}  // namespace enrollment
