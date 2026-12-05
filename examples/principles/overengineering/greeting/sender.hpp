#pragma once

#include <string>
#include <string_view>

#include "greeting.hpp"

// [snippet:sender]
// The one interface this program needs. It hides something external
// (email, SMS, a message queue) and the tests need a fake for it.
// A real program would have an email or SMS class behind it; this example
// has a TerminalSender in main.cpp and a RecordingSender in the tests.
class MessageSender {
public:
    virtual ~MessageSender() = default;
    // Delivers `text` to `address`. std::string_view lets a caller pass a
    // std::string or a "string literal" without copying it; the view is
    // valid only during the call, so a sender that keeps the text must copy it.
    // Not const: sending is an action, and a sender may record or count it.
    virtual void send(std::string_view address, std::string_view text) = 0;

protected:
    MessageSender() = default;
    MessageSender(const MessageSender&) = default;
    MessageSender& operator=(const MessageSender&) = default;
};

// Throws std::invalid_argument for an empty address or a bad trial.
// Builds the message with welcome_message and hands it to `sender`, which
// is borrowed for the call (a reference, not owned). If either check
// fails, it throws before anything is sent.
void send_welcome(const NewUser& user, std::string_view address, MessageSender& sender);
// [/snippet:sender]
