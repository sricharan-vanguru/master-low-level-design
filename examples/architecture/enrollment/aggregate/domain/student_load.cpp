#include "student_load.hpp"

namespace domain {

LoadResult StudentLoad::join(const CourseCode& course) {
    if (courses_.count(course) != 0) return LoadResult::already_joined;
    if (courses_.size() >= max_courses) return LoadResult::at_limit;
    courses_.insert(course);
    return LoadResult::joined;
}

bool StudentLoad::leave(const CourseCode& course) { return courses_.erase(course) != 0; }

}  // namespace domain
