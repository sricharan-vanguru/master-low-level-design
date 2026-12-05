#pragma once

// Flag arguments: a call that reads notification_text(name, false, true),
// and the same function with arguments that say what they mean.

#include <string>

namespace flag_argument {

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). Builds the message sent to a
// customer about their order. Two bools choose what it does: `late` picks
// the apology or the greeting, and `sms` adds the opt-out line that text
// messages need. Two flags make four behaviours, and every one needs a test.
inline std::string notification_text(const std::string& customer, bool late, bool sms) {
    // ?: chooses one of the two sentences. "Sorry, " + customer works
    // because customer is a std::string, so + joins strings.
    std::string text = late ? "Sorry, " + customer + ": your order is running late."
                            : "Hello " + customer + ": your order is on its way.";
    if (sms) {
        text += " Reply STOP to opt out.";
    }
    return text;
}

// At a call site:
//     send(notification_text(customer, false, true));
// Where it goes wrong: a reader cannot tell what false and true mean
// without opening the function, and swapping them still compiles, because
// both parameters are bool. This call means "on time, by SMS".
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// Each choice gets its own enum class, with a name for each option. The
// two are different types, so a Channel cannot be passed where a Progress
// goes: swapping the arguments is now a compile error.
enum class Progress { on_time, late };
enum class Channel { email, sms };

// The same text as the flawed version for each of the four combinations;
// only the way the caller says what they want has changed.
inline std::string notification_text(const std::string& customer, Progress progress,
                                     Channel channel) {
    std::string text = progress == Progress::late
                           ? "Sorry, " + customer + ": your order is running late."
                           : "Hello " + customer + ": your order is on its way.";
    if (channel == Channel::sms) {
        text += " Reply STOP to opt out.";
    }
    return text;
}

// At a call site:
//     send(notification_text(customer, Progress::on_time, Channel::sms));
// The call now reads as a sentence, with no need to open the function.
// [/snippet:fixed]
}  // namespace fixed

}  // namespace flag_argument
