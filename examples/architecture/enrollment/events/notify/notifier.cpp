#include "notifier.hpp"

#include <stdexcept>

namespace notify {

void Notifier::handle(const domain::StudentSeated& event) {
    send(event.student, "you have a seat in " + event.course.text());
}

void Notifier::handle(const domain::StudentWaitlisted& event) {
    send(event.student, "you are number " + std::to_string(event.position) +
                            " on the waitlist for " + event.course.text());
}

void Notifier::handle(const domain::StudentPromoted& event) {
    send(event.student, "a seat opened; you are enrolled in " + event.course.text());
}

void Notifier::handle(const billing::FeeCharged& event) {
    send(event.student,
         "you were charged " + std::to_string(event.amount) + " for " + event.course.text());
}

void Notifier::send(const domain::StudentId& student, const std::string& text) {
    if (addresses_.count(student) == 0) {
        throw std::runtime_error("no mail address for " + student.text());
    }
    sent_.push_back("to " + student.text() + ": " + text);
}

}  // namespace notify
