#include "mvvm.hpp"

#include "screen_text.hpp"

namespace mvvm {

// [snippet:view-model-rules]
// The screen property starts as the course's current screen. Then the
// view model subscribes: on each change, it words the screen again and
// set()s the property, which notifies whoever is bound to it. The model
// only reaches the view through this chain: roster, then view model, then
// the screen property's listeners. message_ and student_text_ are not in
// the list, so they start as empty strings.
RosterViewModel::RosterViewModel(model::Roster& roster)
    : roster_{&roster},
      screen_{text::screen(roster.course())},
      subscription_{roster.on_change([this] { screen_.set(text::screen(roster_->course())); })} {}

// The enroll command. The input is the student_text property, and the
// results are new values in the screen and message properties. It never
// prints; a bound view does that when the properties change.
void RosterViewModel::enroll() {
    // Clear first. set() only notifies when the value changes, so without
    // this, a second identical message would be ignored. Setting "" is
    // itself a change when a message was showing, so listeners are called
    // with an empty message; the terminal view prints nothing for it.
    message_.set("");  // so that the same message twice is still shown twice
    const auto student = domain::StudentId::parse(student_text_.get());
    if (!student) {
        message_.set(text::not_a_student_id(student_text_.get()));
        return;
    }
    const domain::JoinResult result = roster_->enroll(*student);  // updates screen_, if it changed
    message_.set(text::enrolled(*student, result, roster_->course()));
}
// [/snippet:view-model-rules]

void RosterViewModel::drop() {
    message_.set("");
    const auto student = domain::StudentId::parse(student_text_.get());
    if (!student) {
        message_.set(text::not_a_student_id(student_text_.get()));
        return;
    }
    const domain::LeaveResult result = roster_->drop(*student);
    message_.set(text::dropped(*student, result, roster_->course()));
}

void RosterViewModel::unknown_command(std::string_view typed) {
    message_.set("");
    message_.set(text::unknown_command(typed));
}

// [snippet:binding-rules]
// Two bindings, made in the member list, then the first paint.
//  - screen: whenever the screen property changes, print all its lines.
//  - message: whenever the message property changes, read the new text
//    and print it with "-- " in front, unless it is empty (the view
//    model's "clear" step, which should show nothing).
// Each lambda captures only `this` and reads the property again when it
// runs, so it always prints the current value.
TerminalRosterView::TerminalRosterView(RosterViewModel& view_model, std::ostream& out)
    : view_model_{&view_model},
      out_{&out},
      screen_binding_{view_model.screen().subscribe([this] { print_screen(); })},
      message_binding_{view_model.message().subscribe([this] {
          const std::string& text = view_model_->message().get();
          if (!text.empty()) *out_ << "-- " << text << '\n';
      })} {
    print_screen();  // the first paint; the bindings only react to changes
}

// Turns one line into "write the property, then run the command". The
// view does not check the id; the view model's command does.
void TerminalRosterView::typed(std::string_view line) {
    const text::Typed typed = text::split(line);
    if (typed.command == "enroll" || typed.command == "drop") {
        // set() copies the argument into the property; nobody is bound to
        // student_text here, so this notifies no one.
        view_model_->student_text().set(typed.argument);
        if (typed.command == "enroll") {
            view_model_->enroll();
        } else {
            view_model_->drop();
        }
    } else {
        view_model_->unknown_command(typed.command);
    }
}
// [/snippet:binding-rules]

void TerminalRosterView::print_screen() const {
    for (const std::string& line : view_model_->screen().get()) *out_ << line << '\n';
}

}  // namespace mvvm
