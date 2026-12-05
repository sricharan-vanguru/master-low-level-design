#pragma once

#include <cstddef>

#include "course.hpp"
#include "student_load.hpp"

namespace domain {

// [snippet:registrar]
// The domain's answer to "enroll this student in this course": one of four
// outcomes, plus the waitlist place when the answer is waitlisted.
enum class EnrollStatus { seated, waitlisted, already_in_course, at_course_limit };
// A small result struct, returned by value. The `= ...` after each member
// is a default, used when a member is not given; the functions below
// always give both, as in {EnrollStatus::seated, 0}.
struct EnrollDecision {
    EnrollStatus status = EnrollStatus::already_in_course;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

// A domain service: enrolling needs the rules of two aggregates, the
// student's limit and the course's seats, and belongs to neither. It
// changes both objects it is given; the caller must keep both changes
// or neither.
// Both are taken by non-const reference (&): the functions change the very
// objects the caller passes, not copies. They own nothing and keep no
// reference after they return.
EnrollDecision enroll(StudentLoad& load, Course& course);
// Removes the student from the course (seat or waitlist) and, only if they
// were in it, removes the course from their load.
LeaveResult drop(StudentLoad& load, Course& course);
// [/snippet:registrar]

}  // namespace domain
