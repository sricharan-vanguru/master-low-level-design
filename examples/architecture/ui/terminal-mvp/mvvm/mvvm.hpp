#pragma once

#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "observable.hpp"
#include "roster.hpp"
#include "signal.hpp"

namespace mvvm {

// [snippet:view-model]
// The view model is the screen's state and actions, as plain values and
// functions. It does not know any view exists: a view binds to its
// properties and calls its commands.
// It owns its three properties by value and points at the roster, which it
// does not own. It holds no pointer to any view.
class RosterViewModel {
public:
    // Fills the screen property from the course straight away and
    // subscribes to the roster, so the property follows every change.
    explicit RosterViewModel(model::Roster& roster);  // the roster must outlive this
    // Not copyable or movable: its subscription's lambda captures `this`.
    RosterViewModel(const RosterViewModel&) = delete;  // the subscription points at this object
    RosterViewModel& operator=(const RosterViewModel&) = delete;

    // Properties. The screen and the message are for the view to show;
    // the student text is written by the view: what the user typed.
    // The first two are returned as `const` references: a view may read
    // them and subscribe to them, but cannot set them. student_text is
    // returned non-const, because writing it is the view's job.
    const ui::Observable<std::vector<std::string>>& screen() const { return screen_; }
    const ui::Observable<std::string>& message() const { return message_; }
    ui::Observable<std::string>& student_text() { return student_text_; }

    // Commands, which read the student text.
    // enroll and drop take no arguments: their input is whatever student_text
    // holds, and the output is new values in screen and message.
    void enroll();
    void drop();
    void unknown_command(std::string_view typed);

private:
    model::Roster* roster_;
    ui::Observable<std::vector<std::string>> screen_;  // the three lines to show
    ui::Observable<std::string> message_;              // "" means "no message"
    ui::Observable<std::string> student_text_;         // what the user typed
    ui::Subscription subscription_;  // last: cancelled first
};
// [/snippet:view-model]

// [snippet:binding]
// The view: binds to the view model's properties and prints them when
// they change, and turns each typed line into a property write and a
// command. The view model never calls it.
// "Binds" means: subscribes to a property and redraws when it changes.
// The view model and the stream must outlive the view.
class TerminalRosterView {
public:
    TerminalRosterView(RosterViewModel& view_model, std::ostream& out);  // shows the screen now
    // Not copyable or movable: both bindings hold lambdas capturing `this`.
    TerminalRosterView(const TerminalRosterView&) = delete;
    TerminalRosterView& operator=(const TerminalRosterView&) = delete;

    // One typed line: write the argument into student_text, then run the
    // matching command, such as enroll for "enroll S1".
    void typed(std::string_view line);

private:
    void print_screen() const;  // prints the screen property's current lines

    RosterViewModel* view_model_;  // not owned
    std::ostream* out_;            // not owned
    // One subscription per bound property, declared last so they are
    // destroyed (and disconnected) before the pointers above.
    ui::Subscription screen_binding_;
    ui::Subscription message_binding_;
};
// [/snippet:binding]

}  // namespace mvvm
