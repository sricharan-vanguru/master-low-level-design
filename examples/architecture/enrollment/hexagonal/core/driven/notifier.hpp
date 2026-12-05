#pragma once

#include <string_view>

#include "course.hpp"

namespace core {

// [snippet:notifier]
// A driven port for telling a student something. The core decides that
// a student is told and what the message says; the adapter decides how
// it is delivered.
class Notifier {
public:
    virtual ~Notifier() = default;

    // Tells student `to` the message `text`. std::string_view is a
    // read-only view of characters that someone else owns; here, a
    // string the use case built for this call. It is valid only until
    // notify returns, so an adapter that keeps the message for later
    // (a queue, or the tests' recorder) must copy it into a std::string.
    virtual void notify(const domain::StudentId& to, std::string_view text) = 0;

protected:
    Notifier() = default;
    Notifier(const Notifier&) = default;
    Notifier& operator=(const Notifier&) = default;
};
// [/snippet:notifier]

}  // namespace core
