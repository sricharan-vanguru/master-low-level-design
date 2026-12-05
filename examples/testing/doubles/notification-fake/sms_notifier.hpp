#pragma once

#include "reminders.hpp"

namespace clinic {

// [snippet:sms-notifier]
// The adapter from our Notifier port to the vendor's function. It is the
// only code that knows the vendor's status codes. It holds no state: each send is one call
// to the vendor's function.
class SmsNotifier final : public Notifier {
public:
    [[nodiscard]] SendResult send(const std::string& phone, const std::string& text) override;
};
// [/snippet:sms-notifier]

}  // namespace clinic
