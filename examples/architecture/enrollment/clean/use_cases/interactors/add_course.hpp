#pragma once

#include "gateways.hpp"
#include "input_boundaries.hpp"

namespace use_cases {

class AddCourse final : public AddCourseInput {
public:
    // `courses` must outlive the interactor.
    explicit AddCourse(CourseGateway& courses) : courses_{&courses} {}

    AddCourseResponse execute(const AddCourseRequest& request) override;

private:
    CourseGateway* courses_;  // non-owning, never null
};

}  // namespace use_cases
