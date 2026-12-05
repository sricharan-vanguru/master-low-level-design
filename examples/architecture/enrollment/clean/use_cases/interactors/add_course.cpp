#include "add_course.hpp"

namespace use_cases {

AddCourseResponse AddCourse::execute(const AddCourseRequest& request) {
    if (!entities::Course::is_valid_capacity(request.capacity)) {
        return {AddCourseStatus::invalid_capacity, request.code};
    }
    const bool added = courses_->add(entities::Course{request.code, request.title, request.capacity});
    return {added ? AddCourseStatus::added : AddCourseStatus::already_exists, request.code};
}

}  // namespace use_cases
