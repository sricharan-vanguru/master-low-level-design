#include "before.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace before {

void Member::meet(Member& other) {
    if (&other == this || std::ranges::find(contacts_, &other) != contacts_.end()) {
        return;
    }
    contacts_.push_back(&other);
    other.contacts_.push_back(this);
}

void Member::leave() {
    for (Member* contact : contacts_) {
        std::erase(contact->contacts_, this);
    }
    contacts_.clear();
}

// [snippet:before-impl]
// The sender itself walks its contacts and hands each one the line. A
// member it has not met is simply missed: nothing reports it.
void Member::post(const std::string& text) {
    for (Member* contact : contacts_) {
        contact->deliver_from(*this, name_ + ": " + text);
    }
}

// Search the contacts for the name. The early return stops at the first
// match; reaching the end of the loop means "not one of my contacts".
void Member::send(const std::string& to, const std::string& text) {
    for (Member* contact : contacts_) {
        if (contact->name_ == to) {
            contact->deliver_from(*this, name_ + " (direct): " + text);
            return;
        }
    }
    throw std::invalid_argument{"no member named " + to};
}

// The blocking rule lives here, inside each member; a new rule (muting,
// a "do not disturb" mode) is a change to every member.
// Runs on the receiving member: it keeps the line unless it has blocked
// the sender's name.
void Member::deliver_from(const Member& sender, const std::string& line) {
    if (!blocked_.contains(sender.name_)) {
        inbox_.push_back(line);
    }
}
// [/snippet:before-impl]

}  // namespace before
