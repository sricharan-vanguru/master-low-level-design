#include "enrollment.hpp"

#include <utility>
#include <variant>
#include <vector>

namespace app {

// [snippet:enroll]
// The use case: change the course, publish what it recorded, word the
// reply. It names no billing and no notifier; whatever reacts is decided by
// the wiring and the dispatcher behind publisher_.
std::string Enrollment::enroll(const domain::StudentId& student) {
    // The course decides and records an event (none for a refusal).
    const domain::JoinResult result = course_.enroll(student);
    publish_recorded();  // after the change, so handlers see the new state
    const std::string who = student.text();
    const std::string what = course_.code().text();
    switch (result) {
    case domain::JoinResult::seated: return "ok: " + who + " has a seat in " + what;
    case domain::JoinResult::waitlisted: return "ok: " + who + " is waiting for " + what;
    case domain::JoinResult::already_in_course: break;
    }
    return "refused: " + who + " is already in " + what;
}

void Enrollment::publish_recorded() {
    // With a synchronous publisher, a handler that throws leaves here at
    // once: the course has changed, and any later events are lost.
    // take_events empties the course's list and returns it; the returned
    // vector lives until the loop ends. `event` is not const because each
    // one is moved out below.
    for (domain::CourseEvent& event : course_.take_events()) {
        // A CourseEvent has three possible types and an events::Event has
        // four, so one cannot be passed as the other directly. std::visit
        // calls the generic lambda with the concrete struct inside (for
        // example a StudentSeated&), and publish's Event parameter is made
        // from it. std::move hands over the ids instead of copying them.
        std::visit([this](auto& recorded) { publisher_->publish(std::move(recorded)); }, event);
    }
}
// [/snippet:enroll]

std::string Enrollment::drop(const domain::StudentId& student) {
    const domain::LeaveResult result = course_.drop(student);
    publish_recorded();
    const std::string who = student.text();
    const std::string what = course_.code().text();
    switch (result) {
    case domain::LeaveResult::left_seat: return "ok: " + who + " left " + what;
    case domain::LeaveResult::left_waitlist: return "ok: " + who + " left the waitlist for " + what;
    case domain::LeaveResult::not_in_course: break;
    }
    return "refused: " + who + " is not in " + what;
}

}  // namespace app
