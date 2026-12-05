#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <variant>

namespace enrollment {

// [snippet:events]
// What the enrollment module announces after a change. Each event
// carries everything a listener needs, so no listener has to call back
// into this module to find out what happened.
// They are plain structs of strings and numbers, copied freely, and they
// name no private type, so this header can be public.
struct Seated {  // took a free seat at once
    std::string student;
    std::string course_code;
    std::string course_title;
};

struct Promoted {  // moved from the waitlist into a freed seat
    std::string student;
    std::string course_code;
    std::string course_title;
};

struct Waitlisted {
    std::string student;
    std::string course_code;
    std::string course_title;
    std::size_t position = 0;  // from 1
};

// One Event holds exactly one of the three structs at a time, like a box
// with a label saying which kind is inside. A listener asks which one it
// got with std::visit, std::get_if, or std::holds_alternative. A Seated
// (or Promoted, or Waitlisted) value converts to an Event automatically.
using Event = std::variant<Seated, Promoted, Waitlisted>;

// Called synchronously, after the change, once per event. A listener
// must not call back into the module that is publishing.
// std::function<void(const Event&)> can hold any callable (a lambda, a
// function, an object with operator()) that takes an Event and returns
// nothing. An empty std::function holds nothing, and calling it throws
// std::bad_function_call, which is why subscribe refuses one.
using Listener = std::function<void(const Event&)>;
// [/snippet:events]

}  // namespace enrollment
