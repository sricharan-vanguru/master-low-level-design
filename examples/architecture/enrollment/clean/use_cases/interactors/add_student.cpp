#include "add_student.hpp"

namespace use_cases {

AddStudentResponse AddStudent::execute(const AddStudentRequest& request) {
    const bool added = students_->add(entities::Student{request.id, request.name});
    return {added ? AddStudentStatus::added : AddStudentStatus::already_exists, request.id};
}

}  // namespace use_cases
