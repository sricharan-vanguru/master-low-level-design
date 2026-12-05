#pragma once

#include "gateways.hpp"
#include "input_boundaries.hpp"

namespace use_cases {

// Drops a student from a course and promotes the first waiting student.
// It needs no student gateway: dropping does not check registration.
class DropStudent final : public DropStudentInput {
public:
    // Both must outlive the interactor.
    DropStudent(CourseGateway& courses, Notifier& notifier)
        : courses_{&courses}, notifier_{&notifier} {}

    DropResponse execute(const DropRequest& request) override;

private:
    CourseGateway* courses_;  // non-owning, never null
    Notifier* notifier_;      // non-owning, never null
};

}  // namespace use_cases
