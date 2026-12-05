#pragma once

#include "gateways.hpp"
#include "input_boundaries.hpp"

namespace use_cases {

// Reads only: both gateways are held as pointers to const.
class ReportCourse final : public ReportCourseInput {
public:
    // Both must outlive the interactor.
    ReportCourse(const CourseGateway& courses, const StudentGateway& students)
        : courses_{&courses}, students_{&students} {}

    ReportResponse execute(const ReportRequest& request) const override;

private:
    const CourseGateway* courses_;    // non-owning, never null
    const StudentGateway* students_;  // non-owning, never null
};

}  // namespace use_cases
