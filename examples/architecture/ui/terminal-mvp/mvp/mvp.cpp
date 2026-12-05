#include "mvp.hpp"

#include <stdexcept>

#include "screen_text.hpp"

namespace mvp {

// [snippet:presenter-rules]
// Subscribe first, then paint once. From now on, every change to the
// roster, from this presenter or from anywhere else, calls show_roster.
// `subscription_ = ...` uses Subscription's move assignment: the empty
// subscription is replaced by the new connection.
void RosterPresenter::start() {
    subscription_ = roster_->on_change([this] { show_roster(); });
    show_roster();  // the first paint; no change has happened yet
}

// The user asked to enroll whatever they typed. Check the text first: a
// bad id gets a message and the model is never called, so nothing redraws.
// Otherwise call the model, which redraws the screen through start()'s
// subscription before it returns, and then word its answer as a message.
void RosterPresenter::enroll_requested(std::string_view typed) {
    const auto student = domain::StudentId::parse(typed);  // optional: empty if not an id
    if (!student) {
        view_->show_message(text::not_a_student_id(typed));
        return;
    }
    const domain::JoinResult result = roster_->enroll(*student);  // redraws, if it changed
    // The message is worded from the course as it is now, after the
    // change, so "waiting, position 1" counts this student.
    view_->show_message(text::enrolled(*student, result, roster_->course()));
}

// The only place that words the whole screen. The presenter reads the
// model and gives the view finished lines; the view never sees a Course.
void RosterPresenter::show_roster() { view_->show_screen(text::screen(roster_->course())); }
// The same steps as enroll_requested, for a drop. A drop that frees a
// seat may promote the next student; the redraw shows that, because the
// screen is read again from the course.
void RosterPresenter::drop_requested(std::string_view typed) {
    const auto student = domain::StudentId::parse(typed);
    if (!student) {
        view_->show_message(text::not_a_student_id(typed));
        return;
    }
    const domain::LeaveResult result = roster_->drop(*student);
    view_->show_message(text::dropped(*student, result, roster_->course()));
}
// [/snippet:presenter-rules]

void RosterPresenter::unknown_command(std::string_view typed) {
    view_->show_message(text::unknown_command(typed));
}

void TerminalRosterView::typed(std::string_view line) {
    if (presenter_ == nullptr) throw std::logic_error{"no presenter is attached"};
    const text::Typed typed = text::split(line);
    if (typed.command == "enroll") {
        presenter_->enroll_requested(typed.argument);
    } else if (typed.command == "drop") {
        presenter_->drop_requested(typed.argument);
    } else {
        presenter_->unknown_command(typed.command);
    }
}

void TerminalRosterView::show_screen(const std::vector<std::string>& lines) {
    for (const std::string& line : lines) *out_ << line << '\n';
}

void TerminalRosterView::show_message(const std::string& text) { *out_ << "-- " << text << '\n'; }

}  // namespace mvp
