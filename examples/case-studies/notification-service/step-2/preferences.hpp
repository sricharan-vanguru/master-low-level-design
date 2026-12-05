#pragma once

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

#include "message.hpp"
#include "quiet_hours.hpp"

namespace notify {

// [snippet:preferences]
// How to reach a user. An empty string means the user has no address on
// that channel (no phone number given, no app installed).
struct Contact {
    std::string email;
    std::string phone;
    std::string device;  // the push token of the user's app
};

// The user's address on one channel, as a reference into `contact`
// (nothing is copied). The reference is only as good as the Contact it
// points into, so use it while that Contact is still there.
[[nodiscard]] inline const std::string& address(const Contact& contact, Channel channel) noexcept {
    switch (channel) {
        case Channel::email: return contact.email;
        case Channel::sms: return contact.phone;
        case Channel::push: return contact.device;
    }
    // Every path must return a reference to something that lives on, so
    // the fallback is a real member, never a temporary string.
    return contact.email;  // not reached for a valid Channel
}

// Each user's addresses and the channels they turned off, per kind.
// In memory here; in a service, a table that the settings page writes.
// Thread safety: not safe.
class Preferences {
public:
    // Adds or replaces the user's details. contacts_[user] makes an empty
    // entry if there is none yet; the new details are then moved in.
    void set_contact(const std::string& user, Contact contact) { contacts_[user] = std::move(contact); }

    // A user may turn off one kind on one channel ("no SMS for order-shipped").
    // An opt-out is one (user, kind, channel) entry in a set. emplace
    // builds the tuple in place; turning off twice changes nothing.
    void turn_off(const std::string& user, const std::string& kind, Channel channel) {
        off_.emplace(user, kind, channel);
    }
    // Removes the entry; erase of an entry that is not there does nothing.
    void turn_on(const std::string& user, const std::string& kind, Channel channel) {
        off_.erase(std::make_tuple(user, kind, channel));
    }

    // nullptr for a user with no contact details. Read it at once: a later
    // set_contact for the same user changes what it points to.
    [[nodiscard]] const Contact* contact(const std::string& user) const {
        const auto found = contacts_.find(user);
        // found->second is the Contact stored in the map; & gives its address.
        return found == contacts_.end() ? nullptr : &found->second;
    }
    // True if this user turned this kind off on this channel. The
    // notifier asks only for kinds that are not required.
    [[nodiscard]] bool is_off(const std::string& user, const std::string& kind, Channel channel) const {
        return off_.contains(std::make_tuple(user, kind, channel));
    }

    // Throws std::invalid_argument for quiet hours that check() rejects.
    void set_quiet_hours(const std::string& user, QuietHours quiet) {
        check(quiet);
        quiet_[user] = quiet;
    }
    void clear_quiet_hours(const std::string& user) { quiet_.erase(user); }
    // nullptr for a user with no quiet hours. Read it at once, as contact.
    [[nodiscard]] const QuietHours* quiet_hours(const std::string& user) const {
        const auto found = quiet_.find(user);
        return found == quiet_.end() ? nullptr : &found->second;
    }


private:
    std::map<std::string, Contact> contacts_;
    // Every opt-out as a (user, kind, channel) tuple. A std::tuple groups
    // several values into one, and compares them in order, so it can be
    // the element of a std::set.
    std::set<std::tuple<std::string, std::string, Channel>> off_;
    std::map<std::string, QuietHours> quiet_;

};
// [/snippet:preferences]

}  // namespace notify
