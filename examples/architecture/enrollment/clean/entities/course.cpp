#include "course.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace entities {

Course::Course(CourseCode code, std::string title, int capacity)
    : code_{std::move(code)}, title_{std::move(title)}, capacity_{capacity} {
    if (!is_valid_capacity(capacity)) {
        throw std::invalid_argument{"Course: capacity must be at least 1"};
    }
}

// [snippet:course-rules]
EnrollOutcome Course::enroll(const StudentId& student) {
    if (std::ranges::find(seated_, student) != seated_.end()) {
        return {EnrollOutcome::Kind::already_seated, 0};
    }
    if (std::ranges::find(waitlist_, student) != waitlist_.end()) {
        return {EnrollOutcome::Kind::already_waitlisted, 0};
    }
    if (std::ssize(seated_) < capacity_) {
        seated_.push_back(student);
        return {EnrollOutcome::Kind::seated, 0};
    }
    waitlist_.push_back(student);
    return {EnrollOutcome::Kind::waitlisted, waitlist_.size()};
}

DropOutcome Course::drop(const StudentId& student) {
    if (const auto seat = std::ranges::find(seated_, student); seat != seated_.end()) {
        seated_.erase(seat);
        if (waitlist_.empty()) return {DropOutcome::Kind::left_seat, std::nullopt};
        // Moving the id cannot throw, and the vector has room after the
        // erase, so the seat and the waitlist change together.
        seated_.push_back(std::move(waitlist_.front()));
        waitlist_.pop_front();
        return {DropOutcome::Kind::left_seat, seated_.back()};
    }
    if (const auto place = std::ranges::find(waitlist_, student); place != waitlist_.end()) {
        waitlist_.erase(place);
        return {DropOutcome::Kind::left_waitlist, std::nullopt};
    }
    return {DropOutcome::Kind::not_in_course, std::nullopt};
}
// [/snippet:course-rules]

}  // namespace entities
