#pragma once

#include <set>
#include <string>
#include <vector>

#include "event.hpp"

namespace notify {

// [snippet:notifier]
// Tells students what happened. Sending is simulated: a student with no
// known address makes it throw, as an unreachable mail server would.
class Notifier {
public:
    // Makes `student` reachable; until then every message to them throws.
    void add_address(const domain::StudentId& student) { addresses_.insert(student); }

    // One overload per event type; the wiring's generic lambda picks the
    // right one by the event's type. Each words one message and sends it,
    // and throws std::runtime_error if the student has no address (nothing
    // is then added to sent()).
    void handle(const domain::StudentSeated& event);
    void handle(const domain::StudentWaitlisted& event);
    void handle(const domain::StudentPromoted& event);
    void handle(const billing::FeeCharged& event);

    const std::vector<std::string>& sent() const { return sent_; }  // "to S1: ..."

private:
    // Throws std::runtime_error if `student` has no address.
    void send(const domain::StudentId& student, const std::string& text);

    std::set<domain::StudentId> addresses_;  // students who can be reached
    std::vector<std::string> sent_;  // messages "sent", oldest first
};
// [/snippet:notifier]

}  // namespace notify
