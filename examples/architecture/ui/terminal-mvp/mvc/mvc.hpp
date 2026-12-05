#pragma once

#include <ostream>
#include <string>
#include <string_view>

#include "roster.hpp"
#include "signal.hpp"

namespace mvc {

// [snippet:view]
// The view reads the model and draws it whenever the model says it
// changed. It is concrete: it writes to a terminal stream.
// It owns nothing but its subscription: the roster and the stream belong
// to whoever built the view, and the view only points at them.
class RosterView {
public:
    // Subscribes to the roster; both must outlive the view.
    // The roster is taken as `const`: the view may read it and subscribe
    // to it, but has no way to change it.
    RosterView(const model::Roster& roster, std::ostream& out);
    // Deleting the copy operations also stops the compiler from making
    // move operations, so a RosterView can be neither copied nor moved.
    RosterView(const RosterView&) = delete;  // the subscription points at this object
    RosterView& operator=(const RosterView&) = delete;

    void render() const;  // the whole screen, read from the model
    // Prints one message line, starting with "-- ", such as
    // "-- S1 has a seat". The controller calls it; the model never does.
    void show_message(const std::string& text) const;

private:
    // Non-owning pointers to the caller's objects: the view never deletes
    // them. The constructor sets them from references, so they are never null.
    const model::Roster* roster_;
    std::ostream* out_;
    // Members are destroyed in reverse order of declaration, so this one,
    // declared last, is destroyed first and disconnects the lambda that
    // calls render() before anything else in the view is gone.
    ui::Subscription subscription_;  // last: cancelled before the rest is destroyed
};
// [/snippet:view]

// [snippet:controller]
// The controller turns input into calls on the model. It does not draw
// the roster; it only tells the view what the screen alone cannot show.
// It holds non-owning pointers to both; the roster and the view must
// outlive it. It subscribes to nothing, so, unlike the view, it could be
// copied safely.
class RosterController {
public:
    // The roster is non-const here: the controller is the one that changes
    // it. `&roster` stores the address of the caller's object.
    RosterController(model::Roster& roster, const RosterView& view)
        : roster_{&roster}, view_{&view} {}

    // Handles one typed line, such as "enroll S1" or "drop S7".
    void handle(std::string_view line);

private:
    model::Roster* roster_;
    const RosterView* view_;
};
// [/snippet:controller]

}  // namespace mvc
