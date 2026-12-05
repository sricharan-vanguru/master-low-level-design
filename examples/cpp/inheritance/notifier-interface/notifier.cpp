// CPP-10 example: the notifier implementations and the reminder service.
//
// Ownership and thread safety: see notifier.hpp.
#include "notifier.hpp"

#include <stdexcept>
#include <utility>

namespace lld::inheritance {

// [snippet:implementations-impl]
// Email's rule: the recipient must contain an '@' somewhere.
bool EmailNotifier::send(const Message& message) {
    // find returns the position of the first '@', or the special value
    // std::string::npos ("no position") when there is none.
    if (message.recipient.find('@') == std::string::npos) return false;
    outbox_.push_back(message);  // keeps its own copy; the caller's is untouched
    return true;
}

// SMS's rules: the recipient starts with '+', and the text fits in one SMS.
// Each check returns false at once, so a refused message is never stored.
bool SmsNotifier::send(const Message& message) {
    // empty() is tested first: front() on an empty string is undefined
    // behaviour, and `||` stops as soon as its left side is true.
    if (message.recipient.empty() || message.recipient.front() != '+') return false;
    if (message.text.size() > max_length) return false;
    sent_.push_back(message);
    return true;
}
// [/snippet:implementations-impl]

// [snippet:service-impl]
// Refuses a null pointer up front, so every element of channels_ points at a
// real channel and remind never has to check.
void ReminderService::add_channel(std::unique_ptr<Notifier> notifier) {
    if (notifier == nullptr) throw std::invalid_argument("a channel must not be null");
    // A unique_ptr cannot be copied, only moved: std::move hands ownership
    // from the parameter to the new element, leaving the parameter null.
    channels_.push_back(std::move(notifier));
}

// Asks each channel in turn, first added first, and stops at the first one
// that accepts. Returns that channel's name, or "" if every channel refused.
std::string ReminderService::remind(const Message& message) {
    // Each element is borrowed by const reference: a unique_ptr cannot be
    // copied, and the loop must not take ownership away from the vector.
    for (const std::unique_ptr<Notifier>& notifier : channels_) {
        // `->` calls through the pointer. send and channel are virtual, so
        // EmailNotifier::send runs for an email channel, SmsNotifier::send
        // for an SMS one. channel() returns a string_view; std::string(...)
        // copies it into the string this function returns.
        if (notifier->send(message)) return std::string(notifier->channel());  // virtual calls
    }
    return "";  // no channel could deliver the message
}
// [/snippet:service-impl]

}  // namespace lld::inheritance
