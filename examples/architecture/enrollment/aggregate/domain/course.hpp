#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <vector>

#include "events.hpp"
#include "ids.hpp"

namespace domain {

// [snippet:course]
// The answers Course::enroll and Course::drop can give. A refusal, such as
// already_in_course, is an ordinary result the caller checks, not an
// exception: asking twice is something users really do.
enum class JoinResult { seated, waitlisted, already_in_course };
enum class LeaveResult { left_seat, left_waitlist, not_in_course };

// An aggregate root. Everything inside it (the seats, the waitlist, the
// recorded events) is changed only through these member functions, so
// the invariants below hold after every call:
//   - seated().size() <= capacity()
//   - the waitlist is empty while a seat is free
//   - a student appears at most once, in the seats or the waitlist
// Other aggregates are named by id only: a student is a StudentId here.
// A Course owns all of its data by value (no pointers), so copying a
// Course copies its seats, waitlist and events; the registry relies on
// that to try a change on a copy before keeping it.
class Course {
public:
    // Throws std::invalid_argument if capacity is less than 1, so no
    // Course with zero seats can exist. The code is already a valid
    // CourseCode, so it needs no check here.
    Course(CourseCode code, std::string title, int capacity);

    const CourseCode& code() const { return code_; }
    const std::string& title() const { return title_; }
    int capacity() const { return capacity_; }
    const std::vector<StudentId>& seated() const { return seated_; }
    const std::deque<StudentId>& waitlist() const { return waitlist_; }
    // True if the student holds a seat or is anywhere on the waitlist.
    bool contains(const StudentId& student) const;

    // Seats the student if a seat is free, otherwise adds them to the end of
    // the waitlist; either way records one event. A student already in the
    // course gets already_in_course, and nothing changes or is recorded.
    JoinResult enroll(const StudentId& student);
    // Removes the student from the waitlist or their seat. Leaving a seat
    // moves the first student in line into it and records StudentPromoted.
    // A student in neither gets not_in_course, and nothing changes.
    LeaveResult drop(const StudentId& student);  // promotes the next in line

    // Returns the events recorded since the last call, oldest first, and
    // forgets them, so a second call straight after returns an empty list.
    std::vector<CourseEvent> take_events();

private:
    CourseCode code_;
    std::string title_;
    int capacity_;
    std::vector<StudentId> seated_;    // in enrollment order
    // A deque ("double-ended queue") because the waitlist is added to at
    // the back and served from the front; pop_front is cheap on a deque.
    std::deque<StudentId> waitlist_;   // first in line first
    std::vector<CourseEvent> events_;  // not yet taken
};
// [/snippet:course]

}  // namespace domain
