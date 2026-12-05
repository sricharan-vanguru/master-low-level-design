#include "drop_student.hpp"

#include <utility>

#include "course_name.hpp"

namespace use_cases {

DropResponse DropStudent::execute(const DropRequest& request) {
    const auto respond = [&request](DropStatus status, std::optional<std::string> promoted) {
        return DropResponse{status, request.student, request.course, std::move(promoted)};
    };
    std::optional<entities::Course> found = courses_->find(request.course);
    if (!found) return respond(DropStatus::no_such_course, std::nullopt);

    entities::DropOutcome outcome = found->drop(request.student);
    switch (outcome.kind) {
    case entities::DropOutcome::Kind::left_seat:
        courses_->save(*found);
        if (outcome.promoted) {
            notifier_->notify(*outcome.promoted,
                              "a seat opened; you are enrolled in " + course_name(*found));
        }
        return respond(DropStatus::left_seat, std::move(outcome.promoted));
    case entities::DropOutcome::Kind::left_waitlist:
        courses_->save(*found);
        return respond(DropStatus::left_waitlist, std::nullopt);
    case entities::DropOutcome::Kind::not_in_course:
        return respond(DropStatus::not_in_course, std::nullopt);
    }
    return respond(DropStatus::not_in_course, std::nullopt);  // not reached
}

}  // namespace use_cases
