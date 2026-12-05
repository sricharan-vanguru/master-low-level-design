#include "sms_notifier.hpp"

#include "vendor_sms.hpp"

namespace clinic {

// [snippet:sms-notifier-impl]
// Sends through the vendor and translates the vendor's number into a SendResult.
SendResult SmsNotifier::send(const std::string& phone, const std::string& text) {
    // c_str() gives the C-style string the vendor wants. The pointer is valid while the
    // std::string is alive and unchanged, which covers the whole call.
    switch (vendor::sms_send(phone.c_str(), text.c_str())) {
        case 0: return SendResult::sent;
        case 1: return SendResult::rejected;
        case 2: return SendResult::unavailable;
        default: return SendResult::unavailable;  // unknown: assume it may pass later
    }
}
// [/snippet:sms-notifier-impl]

}  // namespace clinic
