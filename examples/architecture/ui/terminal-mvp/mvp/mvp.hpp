#pragma once

#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "roster.hpp"
#include "signal.hpp"

namespace mvp {

// [snippet:view-interface]
// Everything the presenter may ask of a screen. A passive view shows
// exactly what it is given and reports what the user did; it never
// reads the model.
// An interface: `virtual ... = 0` means "no code here; every concrete
// view must supply its own". The terminal view and the tests' FakeView
// both do, and the presenter calls whichever one it was given.
class RosterView {
public:
    // A virtual destructor, so destroying a view through a RosterView
    // pointer runs the concrete view's destructor too.
    virtual ~RosterView() = default;
    // Show exactly these lines as the whole screen. Takes a const
    // reference: the view reads the caller's lines, without a copy, and cannot change them.
    virtual void show_screen(const std::vector<std::string>& lines) = 0;
    // Show one message, already worded by the presenter.
    virtual void show_message(const std::string& text) = 0;
};
// [/snippet:view-interface]

// [snippet:presenter]
// The presenter decides everything the user sees: it handles the view's
// events, calls the model, and formats what the view shows. It knows the
// view only through the interface, so a test can pass a fake.
class RosterPresenter {
public:
    // Both must outlive the presenter.
    // The constructor only stores the two addresses; it subscribes and
    // draws nothing until start() is called.
    RosterPresenter(model::Roster& roster, RosterView& view) : roster_{&roster}, view_{&view} {}
    // Neither copyable nor movable, for the same reason as the MVC view:
    // start() gives the roster a lambda that captures `this`.
    RosterPresenter(const RosterPresenter&) = delete;  // the subscription points at this object
    RosterPresenter& operator=(const RosterPresenter&) = delete;

    void start();  // shows the roster, and keeps it shown as it changes

    // The user's gestures, as the view reports them.
    // `typed` is the text after the command word, such as "S1"; the
    // presenter, not the view, decides whether it is a valid id.
    void enroll_requested(std::string_view typed);
    void drop_requested(std::string_view typed);
    // `typed` here is the command word that was not recognised.
    void unknown_command(std::string_view typed);

private:
    void show_roster();  // words the whole screen and hands it to the view

    model::Roster* roster_;  // not owned
    RosterView* view_;       // not owned; any class that implements RosterView
    ui::Subscription subscription_;  // empty until start(); declared last
};
// [/snippet:presenter]

// [snippet:terminal-view]
// The real screen: prints what it is told, and turns each typed line
// into one of the presenter's gestures.
// `final`: no class may derive from this one. `override` on the two
// functions asks the compiler to check that they really replace the
// interface's functions (a typo in a name or parameter becomes an error).
class TerminalRosterView final : public RosterView {
public:
    explicit TerminalRosterView(std::ostream& out) : out_{&out} {}

    // The second half of a two-way link. The presenter needs the view in
    // its constructor, so the view is built first, without a presenter,
    // and is told about it here, once both exist.
    void attach(RosterPresenter& presenter) { presenter_ = &presenter; }  // must outlive the view's use
    // Splits one typed line and calls the matching gesture on the
    // presenter: "enroll S1" becomes enroll_requested("S1"). Throws
    // std::logic_error if attach has not been called yet.
    void typed(std::string_view line);

    // Both print to the stream and decide nothing: lines as given, and a
    // message as "-- " followed by the text.
    void show_screen(const std::vector<std::string>& lines) override;
    void show_message(const std::string& text) override;

private:
    std::ostream* out_;
    RosterPresenter* presenter_ = nullptr;  // set by attach, not owned
};
// [/snippet:terminal-view]

}  // namespace mvp
