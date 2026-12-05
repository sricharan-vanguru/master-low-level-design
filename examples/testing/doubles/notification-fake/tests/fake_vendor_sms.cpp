#include "fake_vendor_sms.hpp"

#include "vendor_sms.hpp"

namespace {
int status = 0;
std::vector<fake_vendor::Message> sent;
}  // namespace

namespace fake_vendor {

void reset(int status_to_return) {
    status = status_to_return;
    sent.clear();
}

const std::vector<Message>& messages() { return sent; }

}  // namespace fake_vendor

// [snippet:fake-vendor]
// The same signature as the vendor's function, defined by the test. The
// linker resolves SmsNotifier's call to this definition because the real
// library is not linked into the test executable.
// `status` and `sent` are the fake's globals, defined at the top of this file in an unnamed
// namespace, so no other file can see or clash with them.
namespace vendor {
int sms_send(const char* number, const char* text) {
    // Building a Message copies both C strings into std::strings. Keeping the pointers
    // instead would be a bug: they point into the caller's strings, which may be gone
    // by the time the test reads them.
    sent.push_back({number, text});
    return status;  // whatever the test chose with reset()
}
}  // namespace vendor
// [/snippet:fake-vendor]
