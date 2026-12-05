#pragma once

#include "gateways.hpp"
#include "input_boundaries.hpp"

namespace use_cases {

class AddStudent final : public AddStudentInput {
public:
    // `students` must outlive the interactor.
    explicit AddStudent(StudentGateway& students) : students_{&students} {}

    AddStudentResponse execute(const AddStudentRequest& request) override;

private:
    StudentGateway* students_;  // non-owning, never null
};

}  // namespace use_cases
