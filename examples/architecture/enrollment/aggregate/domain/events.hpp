#pragma once

#include <cstddef>
#include <variant>

#include "ids.hpp"

namespace domain {

// [snippet:events]
// Domain events: facts the course records about itself, in the past
// tense. They carry ids, not references, so they stay valid after the
// course that recorded them is gone. Each is a plain struct with public
// members and no functions: data only, copied freely.
struct StudentSeated {
    StudentId student;
    CourseCode course;
};
struct StudentWaitlisted {
    StudentId student;
    CourseCode course;
    std::size_t position;  // from 1
};
struct StudentPromoted {
    StudentId student;
    CourseCode course;
};
// One type that can hold any of the three. A std::variant holds exactly one
// of its listed types at a time and remembers which, so a
// std::vector<CourseEvent> can keep different kinds of event in order. No
// base class, no pointers, no new: each event is stored by value.
using CourseEvent = std::variant<StudentSeated, StudentWaitlisted, StudentPromoted>;
// [/snippet:events]

}  // namespace domain
