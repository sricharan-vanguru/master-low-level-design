#include "mvc.hpp"

#include "screen_text.hpp"

namespace mvc {

// [snippet:view-rules]
// Stores where the roster and the stream are, then subscribes. The
// lambda `[this] { render(); }` captures only the pointer `this`, so each
// time the roster announces a change, it calls render() on this very
// view. The members are set in declaration order, so roster_ and out_
// are ready before subscription_ connects the lambda. Nothing is drawn
// yet: the first paint is an explicit render() call (see main.cpp).
RosterView::RosterView(const model::Roster& roster, std::ostream& out)
    : roster_{&roster}, out_{&out}, subscription_{roster.on_change([this] { render(); })} {}

// Draws the whole screen from the current course, every time. It never
// works out "what changed": it asks text::screen for all three lines and
// writes each one. *out_ is the stream the pointer refers to.
void RosterView::render() const {
    for (const std::string& line : text::screen(roster_->course())) *out_ << line << '\n';
}
// [/snippet:view-rules]

void RosterView::show_message(const std::string& text) const { *out_ << "-- " << text << '\n'; }

// [snippet:handle]
// One typed line, in three steps: split it, refuse what is not a known
// command or a valid id (a message only; the model is not touched), then
// call the model and add the message that describes its answer.
void RosterController::handle(std::string_view line) {
    const text::Typed typed = text::split(line);  // "drop S1" is {"drop", "S1"}
    // Early return: anything but the two commands gets a message and stops.
    if (typed.command != "enroll" && typed.command != "drop") {
        view_->show_message(text::unknown_command(typed.command));
        return;
    }
    // parse returns a std::optional<StudentId>: an id if the text is one
    // (such as "S1"), or empty if not (such as "s9"). `auto` saves writing
    // that type out. An empty optional is false, so `!student` means
    // "not a valid id".
    const auto student = domain::StudentId::parse(typed.argument);
    if (!student) {
        view_->show_message(text::not_a_student_id(typed.argument));
        return;
    }
    // The model's change redraws the view through its subscription;
    // the controller adds the message.
    // So the order on screen is: the new roster first, if the model changed
    // (printed inside roster_->enroll or drop, by the view's lambda), then the message.
    // `*student` takes the StudentId out of the optional; it is safe because
    // the check above returned early when the optional was empty.
    if (typed.command == "enroll") {
        const domain::JoinResult result = roster_->enroll(*student);
        view_->show_message(text::enrolled(*student, result, roster_->course()));
    } else {
        const domain::LeaveResult result = roster_->drop(*student);
        view_->show_message(text::dropped(*student, result, roster_->course()));
    }
}
// [/snippet:handle]

}  // namespace mvc
