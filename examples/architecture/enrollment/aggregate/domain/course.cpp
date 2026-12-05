#include "course.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace domain {

Course::Course(CourseCode code, std::string title, int capacity)
    : code_{std::move(code)}, title_{std::move(title)}, capacity_{capacity} {
    if (capacity_ < 1) throw std::invalid_argument{"Course: capacity must be at least 1"};
}

bool Course::contains(const StudentId& student) const {
    return std::find(seated_.begin(), seated_.end(), student) != seated_.end() ||
           std::find(waitlist_.begin(), waitlist_.end(), student) != waitlist_.end();
}

// [snippet:course-rules]
// The order inside each function matters: every check comes before the
// first change, so a refusal leaves the course exactly as it was.
JoinResult Course::enroll(const StudentId& student) {
    // Refuse a second place for the same student, in a seat or in line.
    if (contains(student)) return JoinResult::already_in_course;
    // A seat is free while fewer students are seated than the capacity.
    // seated_.size() is an unsigned std::size_t and capacity_ is an int;
    // static_cast converts the int so both sides have the same type. It is
    // safe because the constructor made sure capacity_ is at least 1.
    if (seated_.size() < static_cast<std::size_t>(capacity_)) {
        seated_.push_back(student);  // a copy of the id; the caller keeps theirs
        // Record what happened; nothing is sent from here. The
        // StudentSeated holds copies of both ids and is converted to a
        // CourseEvent (a std::variant) as it is added. If this push_back
        // runs out of memory and throws, the student is seated with no
        // event; the registry works on a copy, so that copy is discarded.
        events_.push_back(StudentSeated{student, code_});
        return JoinResult::seated;
    }
    // No seat free: join the back of the line. The waitlist is only ever
    // non-empty when every seat is taken, so this keeps the invariant.
    waitlist_.push_back(student);
    // After the push_back, size() is this student's place, counting from
    // 1: the first student to wait sees 1, the next sees 2.
    events_.push_back(StudentWaitlisted{student, code_, waitlist_.size()});
    return JoinResult::waitlisted;
}

// Leaving has three cases: the student is waiting, seated, or not here.
// The waitlist is searched first; a student is never in both places.
LeaveResult Course::drop(const StudentId& student) {
    // std::find returns an iterator (a position) to the first match, or
    // waitlist_.end() ("one past the last", meaning "not found").
    const auto waiting = std::find(waitlist_.begin(), waitlist_.end(), student);
    if (waiting != waitlist_.end()) {
        // Leaving the line frees no seat, so nobody is promoted and no
        // event is recorded. The iterator is used once, then not again:
        // erase makes iterators into the deque invalid.
        waitlist_.erase(waiting);
        return LeaveResult::left_waitlist;
    }
    const auto seat = std::find(seated_.begin(), seated_.end(), student);
    if (seat == seated_.end()) return LeaveResult::not_in_course;  // in neither: change nothing
    // erase removes the id and shifts the later ids down one place, so the
    // remaining seats stay in enrollment order.
    seated_.erase(seat);
    // Right here a seat is free while someone may still be waiting: the
    // invariant is broken for these few lines, which no caller can see.
    if (!waitlist_.empty()) {  // keep "no waitlist while a seat is free"
        // A seat was just freed, so this push_back cannot reallocate, and
        // moving the id cannot throw.
        // std::move hands the id's text over instead of copying it; the
        // moved-from id left at the front is removed by pop_front at once.
        seated_.push_back(std::move(waitlist_.front()));
        waitlist_.pop_front();
        // seated_.back() is the student just promoted (the last one added).
        events_.push_back(StudentPromoted{seated_.back(), code_});
    }
    return LeaveResult::left_seat;
}
// [/snippet:course-rules]

// std::exchange puts an empty vector into events_ and returns what was
// there before, in one step: the caller gets the events, the course keeps none.
std::vector<CourseEvent> Course::take_events() { return std::exchange(events_, {}); }

}  // namespace domain
