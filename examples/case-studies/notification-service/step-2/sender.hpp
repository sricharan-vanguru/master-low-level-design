#pragma once

#include <string>

#include "message.hpp"

namespace notify {

// [snippet:sender]
// A provider's answer, reduced to the three things the notifier can do
// next: stop (sent), schedule another try (retry_later), or give up
// (rejected).
enum class SendStatus {
    sent,         // the provider accepted the message
    retry_later,  // it may work later: the provider is busy, down, or did not answer
    rejected,     // it will never work: a bad address, an unknown device
};

// What send returns: the status, plus the provider's own words for
// people to read. `= SendStatus::sent` gives the member a default, so a
// SendResult made with no arguments is "sent" with no detail.
struct SendResult {
    SendStatus status = SendStatus::sent;
    std::string detail;  // the provider's reason, kept in the delivery record
};

// One way to reach a user. Every provider's client library has its own
// calls and its own way to fail; each Sender is an adapter that turns a
// Message into that provider's call, and the provider's answer into a
// SendResult. Nothing outside the adapters knows any provider's API.
//
// A provider's failure is a SendResult, not an exception. send may still
// throw for something like std::bad_alloc; the Notifier treats any
// exception as retry_later.
class Sender {
public:
    // Virtual, so that destroying an adapter through a Sender pointer (as
    // the notifier's std::unique_ptr<Sender> does) runs the adapter's own
    // destructor too.
    virtual ~Sender() = default;
    // `= 0` makes these pure virtual: Sender has no code for them, and
    // every adapter must write its own. channel() says which channel the
    // adapter serves; the notifier files each sender under that channel.
    [[nodiscard]] virtual Channel channel() const noexcept = 0;
    // Tries once to hand the message to the provider. No retrying here:
    // that is the notifier's job.
    [[nodiscard]] virtual SendResult send(const Message& message) = 0;

protected:
    // Protected: only an adapter can create, copy, or assign the Sender
    // part of itself. So code holding two Sender& cannot write a = b,
    // which would copy only the Sender part and none of the adapter's
    // own data (slicing).
    Sender() = default;
    Sender(const Sender&) = default;
    Sender& operator=(const Sender&) = default;
};
// [/snippet:sender]

}  // namespace notify
