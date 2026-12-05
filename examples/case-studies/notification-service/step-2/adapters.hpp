#pragma once

#include <string>
#include <utility>

#include "providers.hpp"
#include "sender.hpp"

namespace notify {

// [snippet:adapters]
// Each adapter refers to a provider client it does not own; the client
// must outlive the adapter. Thread safety: as the client (not safe).
//
// `final` means no class may derive from these. `override` asks the
// compiler to check that each function really replaces one in Sender.
// Each stores a pointer, not a reference, to its client: a pointer
// member keeps the adapter assignable, and a raw pointer says "used
// here, owned elsewhere".

// Email through acme_mail. `from` is the shop's sender address, put on
// every envelope; it is moved into from_ rather than copied.
class EmailSender final : public Sender {
public:
    EmailSender(acme_mail::Client& client, std::string from) : client_(&client), from_(std::move(from)) {}

    [[nodiscard]] Channel channel() const noexcept override { return Channel::email; }
    [[nodiscard]] SendResult send(const Message& message) override;

private:
    acme_mail::Client* client_;
    std::string from_;
};

// Texts through textly. `explicit`: a Gateway is never silently turned
// into an SmsSender.
class SmsSender final : public Sender {
public:
    explicit SmsSender(textly::Gateway& gateway) : gateway_(&gateway) {}

    [[nodiscard]] Channel channel() const noexcept override { return Channel::sms; }
    [[nodiscard]] SendResult send(const Message& message) override;

private:
    textly::Gateway* gateway_;
};

// Pushes through pushy, to the device token in Message::to.
class PushSender final : public Sender {
public:
    explicit PushSender(pushy::Api& api) : api_(&api) {}

    [[nodiscard]] Channel channel() const noexcept override { return Channel::push; }
    [[nodiscard]] SendResult send(const Message& message) override;

private:
    pushy::Api* api_;
};
// [/snippet:adapters]

}  // namespace notify
