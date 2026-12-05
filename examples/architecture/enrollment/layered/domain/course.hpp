#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace domain {

using StudentId = std::string;
using CourseCode = std::string;

struct Student {
    StudentId id;
    std::string name;
};

// [snippet:outcomes]
// What Course::enroll did, as plain data instead of a reply sentence. The
// domain reports the result; the presentation layer decides the wording.
// Kind names the four possible results; `position` matters only for
// `waitlisted` and is 0 otherwise. The `= ...` after each member is its
// default value, so `EnrollOutcome{}` is always fully set.
struct EnrollOutcome {
    enum class Kind { seated, waitlisted, already_seated, already_waitlisted };
    Kind kind = Kind::seated;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

// What Course::drop did. `promoted` is a std::optional: it holds a student
// id only when the drop freed a seat and someone moved up from the
// waitlist, and is empty (std::nullopt) in every other case.
struct DropOutcome {
    enum class Kind { left_seat, left_waitlist, not_in_course };
    Kind kind = Kind::not_in_course;
    std::optional<StudentId> promoted;  // who took the freed seat, if anyone
};
// [/snippet:outcomes]

// [snippet:course]
// A course with limited seats and a first-come waitlist. It keeps its
// own rules: never more seated students than seats, nobody listed twice,
// and a freed seat goes to the first student waiting. It knows nothing
// about commands, storage, or email.
class Course {
public:
    // Static, so a caller can check a capacity before trying to build a
    // Course (the service does, to refuse with a reply instead of throwing).
    static bool is_valid_capacity(int capacity) { return capacity >= 1; }

    // Throws std::invalid_argument unless is_valid_capacity(capacity).
    // code and title are taken by value and moved into the members.
    Course(CourseCode code, std::string title, int capacity);

    // The two rules. Neither throws for an ordinary refusal such as "already
    // enrolled": each returns an outcome saying what happened, and a refusal
    // leaves the course unchanged.
    EnrollOutcome enroll(const StudentId& student);
    DropOutcome drop(const StudentId& student);

    // Read-only views of the state. The strings and lists come back as const
    // references, so the caller sees the real list without copying it and cannot change it:
    // only enroll and drop change a Course.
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

}  // namespace domain
