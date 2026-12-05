// CPP-10 example: a reminder service that tries email, then SMS.
//
// Ownership: main owns the service, which owns the notifiers.
// Thread safety: single-threaded.
#include "notifier.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

using lld::inheritance::EmailNotifier;
using lld::inheritance::Message;
using lld::inheritance::ReminderService;
using lld::inheritance::SmsNotifier;

int main() {
    // [snippet:usage]
    ReminderService service;
    // std::make_unique<EmailNotifier>() creates an EmailNotifier on the heap
    // and returns a std::unique_ptr<EmailNotifier> that owns it. It converts
    // to std::unique_ptr<Notifier> on the way in, and the service now owns
    // it. The order matters: email is tried first, then SMS.
    service.add_channel(std::make_unique<EmailNotifier>());
    service.add_channel(std::make_unique<SmsNotifier>());

    // Three reminders, each built from {recipient, text}: one email address,
    // one phone number, and one that neither channel accepts.
    const std::vector<Message> reminders{
        {"ada@example.org", "Middlemarch is due tomorrow"},
        {"+447700900123", "Emma is due tomorrow"},
        {"unknown", "Ivanhoe is overdue"},
    };
    for (const Message& reminder : reminders) {
        const std::string channel = service.remind(reminder);
        // `?:` picks "not delivered" when remind returned "", otherwise
        // "sent by email" or "sent by sms".
        std::cout << reminder.recipient << ": "
                  << (channel.empty() ? "not delivered" : "sent by " + channel) << '\n';
    }
    // [/snippet:usage]
}
