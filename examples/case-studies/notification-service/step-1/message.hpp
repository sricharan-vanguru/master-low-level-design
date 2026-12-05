#pragma once

#include <map>
#include <string>
#include <string_view>

namespace notify {

// [snippet:message]
// The three ways to reach a user. `enum class` keeps the names inside
// the type (Channel::sms), and its values have an order (email, then
// sms, then push), which is why the notifier's results come out in
// that order: they are kept in std::map containers keyed by Channel.
enum class Channel { email, sms, push };

// The channel's name for printing ("email"). It returns a
// std::string_view, a read-only view of characters that are stored
// elsewhere; here they are string literals, which live for the whole
// program, so the view never dangles. constexpr lets it run at compile
// time when the channel is known then.
[[nodiscard]] constexpr std::string_view to_string(Channel channel) noexcept {
    switch (channel) {
        case Channel::email: return "email";
        case Channel::sms: return "sms";
        case Channel::push: return "push";
    }
    return "?";  // only for a value outside the enum, which a cast could make
}

// What a caller asks for: tell one user that something happened.
// id is the idempotency key. It names the event, not the call: a caller
// that is unsure whether its first call worked calls again with the same
// id, and the user still hears about the event once per channel.
struct Notification {
    std::string id;                             // "order-1234-shipped"
    std::string user;                           // "u-42"
    std::string kind;                           // "order-shipped"
    std::map<std::string, std::string> fields;  // values for the templates
    // fields maps a placeholder name to its text: {"order", "1234"} fills
    // {order}. Every placeholder in the kind's templates needs an entry.
};

// One rendered message for one channel, ready for a provider. The
// notifier fills it in: the placeholders are already replaced, and `to`
// is the user's address on this channel. A plain struct, copied and
// moved like a value; it holds no pointers.
struct Message {
    std::string id;  // the notification's id, for providers that deduplicate
    Channel channel = Channel::email;
    std::string to;       // an email address, a phone number, or a device token
    std::string subject;  // empty for SMS
    std::string body;
};
// [/snippet:message]

}  // namespace notify
