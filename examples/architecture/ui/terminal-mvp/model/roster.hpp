#pragma once

#include <functional>

#include "course.hpp"
#include "ids.hpp"
#include "signal.hpp"

namespace model {

// [snippet:roster]
// The model: one course and its rules. It knows nothing about screens or
// input; it only announces that it changed, and lets anyone read it.
// All three versions (MVC, MVP, MVVM) use this same class unchanged.
// Owns its Course by value. Views, presenters, and view models hold a
// plain pointer to a Roster, so a Roster must outlive all of them.
class Roster {
public:
    // Takes the course by value and moves it into the member: the caller's
    // course (often a temporary) is handed over, not copied a second time.
    explicit Roster(domain::Course course) : course_{std::move(course)} {}
    // Not copyable: views and presenters point at this object, and a copy
    // would be a second roster that none of them watch. Deleting the copy
    // operations also means the compiler declares no move operations, so
    // a Roster cannot be moved either.
    Roster(const Roster&) = delete;  // views and presenters point at it
    Roster& operator=(const Roster&) = delete;

    // Read-only access: a screen may look at the course but cannot change
    // it without going through enroll and drop below.

    const domain::Course& course() const { return course_; }

    // The two actions. Each passes the request to the course, returns the
    // course's answer unchanged, and announces a change only if the
    // course really changed (see roster.cpp).
    domain::JoinResult enroll(const domain::StudentId& student);
    domain::LeaveResult drop(const domain::StudentId& student);

    // Called after every change. It says nothing about what changed:
    // each observer reads what it shows.
    // `listener` is any function taking nothing and returning nothing,
    // usually a lambda. The returned Subscription keeps it connected; when
    // the Subscription is destroyed, the listener is disconnected.
    // [[nodiscard]] makes the compiler warn if a caller drops the result,
    // which would disconnect the listener at once. The function is const
    // because subscribing does not change the course (see Signal::connect).
    [[nodiscard]] ui::Subscription on_change(std::function<void()> listener) const {
        return changed_.connect(std::move(listener));
    }

private:
    domain::Course course_;  // the state and its rules, owned by value
    ui::Signal changed_;     // the list of listeners to call after a change
};
// [/snippet:roster]

}  // namespace model
