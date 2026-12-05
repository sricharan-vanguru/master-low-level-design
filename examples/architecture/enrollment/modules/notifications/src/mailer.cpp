#include "notifications/mailer.hpp"

#include <string>
#include <variant>

namespace notifications {

namespace {

// [snippet:messages]
// The wording of every message lives here, in the module that sends them.
// Three overloads with one name, one per event type. Mailer::on calls
// message_for with whichever event it received, and the compiler picks
// the overload whose parameter type matches. Each returns the text after
// "notify <student>: "; for example a Seated event for CS101 gives
// "you have a seat in CS101 Software Design".
std::string message_for(const enrollment::Seated& event) {
    return "you have a seat in " + event.course_code + ' ' + event.course_title;
}

std::string message_for(const enrollment::Promoted& event) {
    return "a seat opened; you are enrolled in " + event.course_code + ' ' + event.course_title;
}

// std::to_string turns the waitlist position (a number) into text.
std::string message_for(const enrollment::Waitlisted& event) {
    return "you are number " + std::to_string(event.position) + " on the waitlist for " +
           event.course_code + ' ' + event.course_title;
}
// [/snippet:messages]

}  // namespace

void Mailer::on(const enrollment::Event& event) {
    std::visit(
        [this](const auto& happened) {
            *out_ << "notify " << happened.student << ": " << message_for(happened) << '\n';
        },
        event);
}

}  // namespace notifications
