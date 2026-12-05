#include "adapters.hpp"

namespace notify {

// [snippet:adapters-impl]
// acme_mail answers with an HTTP-style number. 2xx means accepted; 429
// (too many requests), 503 (unavailable), and 504 (timed out) may work
// later; any other code (400, a bad request) never will.
SendResult EmailSender::send(const Message& message) {
    // The braces build an acme_mail::Envelope field by field, in the order
    // its members are declared: from, to, subject, text, dedupe_key.
    // The notification id is the dedupe key, so a retry after a lost
    // reply is not a second email.
    const int status = client_->submit({from_, message.to, message.subject, message.body, message.id});
    const std::string detail = "status " + std::to_string(status);  // "status 202"
    // `return {..., ...}` builds the SendResult from a status and a detail.
    if (status >= 200 && status < 300) return {SendStatus::sent, detail};
    if (status == 429 || status == 503 || status == 504) return {SendStatus::retry_later, detail};
    return {SendStatus::rejected, detail};
}

// textly says nothing on success and throws textly::Error on failure,
// with a flag for "worth trying again". Only that exception type is
// caught: anything else is not a provider answer, so it goes up to the
// notifier, which treats it as retry_later.
SendResult SmsSender::send(const Message& message) {
    try {
        gateway_->send_text(message.to, message.body);
        return {SendStatus::sent, ""};
    } catch (const textly::Error& error) {
        // ?: picks retry_later if the error is retryable, else rejected.
        // what() is the error's message, kept as the detail.
        return {error.retryable() ? SendStatus::retry_later : SendStatus::rejected, error.what()};
    }
}

// pushy answers with its own enum; each value maps to one SendStatus.
// The subject becomes the push's title.
SendResult PushSender::send(const Message& message) {
    switch (api_->push(message.to, message.subject, message.body)) {
        case pushy::Result::ok: return {SendStatus::sent, ""};
        case pushy::Result::unregistered_device: return {SendStatus::rejected, "device not registered"};
        case pushy::Result::unavailable: return {SendStatus::retry_later, "push service unavailable"};
    }
    // Reached only for a value the switch does not list, such as one a
    // newer library version adds. Never retried: it is not understood.
    return {SendStatus::rejected, "unknown push result"};
}
// [/snippet:adapters-impl]

}  // namespace notify
