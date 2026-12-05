#pragma once

#include <string_view>

#include "billing.hpp"
#include "course.hpp"
#include "notifier.hpp"
#include "wiring.hpp"

inline domain::StudentId student(std::string_view text) { return *domain::StudentId::parse(text); }
inline domain::CourseCode cs101() { return *domain::CourseCode::parse("CS101"); }
inline domain::Course course(int seats) { return domain::Course{cs101(), "Software Design", seats}; }

// The program's components, wired as in main. Not copyable or movable:
// the subscriptions refer to the members.
struct Components {
    Components() { app::wire(subscribers, billing, notifier); }
    Components(const Components&) = delete;
    Components& operator=(const Components&) = delete;

    billing::Billing billing{100};
    notify::Notifier notifier;  // no addresses until a test adds them
    events::Subscribers subscribers;
};
