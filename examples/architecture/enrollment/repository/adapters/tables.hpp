#pragma once

#include <map>

#include "course.hpp"
#include "ids.hpp"
#include "student_load.hpp"

namespace adapters {

// [snippet:tables]
// Every stored aggregate, keyed by its root's id. Both storage adapters
// keep their data in this shape, and a unit of work keeps its pending
// changes in it too.
// A plain struct of two maps, copied and moved by value. std::map keeps
// its keys sorted, which is why the file lists courses and students in
// order of their ids.
struct Tables {
    std::map<domain::CourseCode, domain::Course> courses;
    std::map<domain::StudentId, domain::StudentLoad> loads;
};

// Returns `base` with every entry of `changes` added or replaced.
// `base` is taken by value, so the function works on its own copy: the
// caller's tables are not changed, and if copying or inserting throws,
// they are still exactly as they were.
Tables merged(Tables base, const Tables& changes);
// [/snippet:tables]

}  // namespace adapters
