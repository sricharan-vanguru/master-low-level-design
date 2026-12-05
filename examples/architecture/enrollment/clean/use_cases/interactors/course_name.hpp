#pragma once

#include <string>

#include "course.hpp"

namespace use_cases {

// How a course is named in a notification. Private to the interactors.
inline std::string course_name(const entities::Course& course) {
    return course.code() + ' ' + course.title();
}

}  // namespace use_cases
