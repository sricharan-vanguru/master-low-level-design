#include "course.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace domain {

Course::Course(CourseCode code, std::string title, int capacity)
    : code_{std::move(code)}, title_{std::move(title)}, capacity_{capacity} {
    if (!is_valid_capacity(capacity)) {
        throw std::invalid_argument{"Course: capacity must be at least 1"};
    }
}

// [snippet:course-rules]
// The enrollment rule. Input: a student id; the course does not check that
// the student exists (the service does that). Result: an outcome saying
// what happened. The order of checks matters: duplicates are refused first,
// so a student can never be listed twice, and only then is a free seat or
// the waitlist chosen. The two refusals return before any change.
EnrollOutcome Course::enroll(const StudentId& student) {
    // std::ranges::find scans the list from the front and returns an
    // iterator to the first match, or end() if there is none.
    if (std::ranges::find(seated_, student) != seated_.end()) {
        // `return {kind, 0};` builds an EnrollOutcome from a brace list, in
        // the order its members are declared: kind, then position.
        return {EnrollOutcome::Kind::already_seated, 0};
    }
    if (std::ranges::find(waitlist_, student) != waitlist_.end()) {
        return {EnrollOutcome::Kind::already_waitlisted, 0};
    }
    // std::ssize returns a signed size, so it compares cleanly with the int
    // capacity_. A free seat means the waitlist is empty, so taking the seat
    // cannot jump ahead of anyone who is waiting.
    if (std::ssize(seated_) < capacity_) {
        seated_.push_back(student);  // copies the id into the course
        return {EnrollOutcome::Kind::seated, 0};
    }
    // Full: join the back of the line. The new length is this student's
    // position, counted from 1.
    waitlist_.push_back(student);
    return {EnrollOutcome::Kind::waitlisted, waitlist_.size()};
}

// The drop rule. A seated student gives up their seat, and the first
// student waiting (if any) takes it; a waiting student just leaves the
// line; anyone else gets not_in_course and nothing changes. Students
// behind a student who leaves the waitlist move up one place, because
// erase closes the gap. The course only reports what changed; telling
// anyone is the service's job.
DropOutcome Course::drop(const StudentId& student) {
    // `if (init; condition)`: `seat` is the search result, and it exists
    // only inside this if, which is the only place it is needed.
    if (const auto seat = std::ranges::find(seated_, student); seat != seated_.end()) {
        // erase removes that one id; the iterator `seat` is not used again,
        // which matters because erase invalidates it.
        seated_.erase(seat);
        if (waitlist_.empty()) return {DropOutcome::Kind::left_seat, std::nullopt};
        // Moving the id cannot throw, and the vector has room after the
        // erase, so the seat and the waitlist change together.
        // std::move hands the id string over instead of copying it; the
        // emptied string at the front is then removed with pop_front.
        seated_.push_back(std::move(waitlist_.front()));
        waitlist_.pop_front();
        // seated_.back() is the promoted student, just added; the return
        // copies the id into the outcome's optional.
        return {DropOutcome::Kind::left_seat, seated_.back()};
    }
    if (const auto place = std::ranges::find(waitlist_, student); place != waitlist_.end()) {
        waitlist_.erase(place);
        return {DropOutcome::Kind::left_waitlist, std::nullopt};
    }
    return {DropOutcome::Kind::not_in_course, std::nullopt};
}
// [/snippet:course-rules]

}  // namespace domain
