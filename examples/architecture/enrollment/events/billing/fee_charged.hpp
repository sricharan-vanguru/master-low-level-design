#pragma once

#include "ids.hpp"

namespace billing {

// [snippet:fee-charged]
// An event billing publishes, not the course: a fact about money.
// Like the course's events, it is a plain struct of values (ids and an
// amount), in the past tense, so it can be copied into a queue safely.
struct FeeCharged {
    domain::StudentId student;
    domain::CourseCode course;
    int amount;
};
// [/snippet:fee-charged]

}  // namespace billing
