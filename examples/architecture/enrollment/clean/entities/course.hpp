#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace entities {

using StudentId = std::string;
using CourseCode = std::string;

struct Student {
    StudentId id;
    std::string name;
};

// [snippet:outcomes]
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
// [/snippet:outcomes]

// [snippet:course]
// The same rules as the layered version's Course. It is a value type:
// copying a Course copies its seats and waitlist, which is what lets a
// store hand out copies and take changed ones back.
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

}  // namespace entities
