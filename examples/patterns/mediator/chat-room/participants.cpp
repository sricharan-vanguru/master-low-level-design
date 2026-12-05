#include "participants.hpp"

#include <string>

// [snippet:member-impl]
// Formats one delivered message as a screen line. The room has already
// decided that this member should see it, so there is nothing to check
// here except which kind of message it is. The ChatRoom parameter has no
// name because a member never answers; that also avoids an "unused
// parameter" warning.
void Member::receive(const Message& message, ChatRoom&) {
    if (message.from.empty()) {  // a notice from the room: "* ana joined"
        inbox_.push_back("* " + message.text);
    } else if (!message.to.empty()) {  // a direct message, so it must be for us
        inbox_.push_back(message.from + " (direct): " + message.text);
    } else {  // an ordinary post to everyone
        inbox_.push_back(message.from + ": " + message.text);
    }
}
// [/snippet:member-impl]

// [snippet:bot-impl]
// Ignores everything except the exact text "!rules", and answers that by
// posting the rules to the whole room, under its own name.
void RulesBot::receive(const Message& message, ChatRoom& room) {
    if (message.text == "!rules") {
        ++answered_;
        // Posting from inside receive: the room queues this reply and
        // delivers it after everyone has seen the question.
        room.post(name(), rules_);
    }
}
// [/snippet:bot-impl]
