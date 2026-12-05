#pragma once

#include <cstdint>
#include <deque>
#include <map>
#include <string>

#include "course.hpp"
#include "ids.hpp"
#include "student_load.hpp"

namespace app {

// [snippet:tables]
// A message for billing, written to the outbox in the same transaction
// as the change that caused it, so it is committed only if the change is.
struct ChargeMessage {
    std::string id;  // unique, so billing can recognize a repeat
    domain::StudentId student;
    domain::CourseCode course;
    int amount = 0;  // decided when the seat is taken, not when delivered
};

// Everything the enrollment store holds, as one value. A transaction
// copies all of it and commits all of it, so a course, a load, and an
// outbox message changed together are kept together or not at all.
// The members are standard containers, whose move assignment is
// noexcept, which is what Store's static_assert requires.
struct EnrollmentTables {
    std::map<domain::CourseCode, domain::Course> courses;     // one aggregate per course
    std::map<domain::StudentId, domain::StudentLoad> loads;  // one per student
    // Messages waiting for the relay, oldest at the front. A deque,
    // because the relay removes from the front and enroll adds at the back.
    std::deque<ChargeMessage> outbox;
    // The number in the next message id: 1 gives "m1". It is in the
    // tables, so it is committed or rolled back with the messages; a
    // failed commit does not use up a number.
    std::uint64_t next_message = 1;
};
// [/snippet:tables]

}  // namespace app
