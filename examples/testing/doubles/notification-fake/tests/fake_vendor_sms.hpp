#pragma once

// Controls for the fake vendor library in fake_vendor_sms.cpp. The test
// executable links that file instead of the real library, so every call
// SmsNotifier makes to vendor::sms_send lands here.

#include <string>
#include <vector>

namespace fake_vendor {

struct Message {
    std::string number;
    std::string text;
};

// [snippet:fake-vendor-controls]
// Global, because the vendor function is a free function with no object
// to hold its state. Call reset() at the start of every test.
// reset: forget every recorded message, and make each later sms_send return this status.
void reset(int status_to_return);
// Every message sms_send received since the last reset, oldest first. A reference to the
// fake's own vector, not a copy: later sends add to what it shows.
[[nodiscard]] const std::vector<Message>& messages();
// [/snippet:fake-vendor-controls]

}  // namespace fake_vendor
