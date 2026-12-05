#include "fake_vendor_sms.hpp"
#include "sms_notifier.hpp"

#include <lld_test.hpp>

using clinic::SendResult;
using clinic::SmsNotifier;

// [snippet:link-seam-tests]
// These tests use the real SmsNotifier. Its call to vendor::sms_send reaches the fake in
// fake_vendor_sms.cpp, because that is the only definition linked into this test program.

// Status 0 ("accepted"): proves the adapter says sent, and passes the number and text on as
// they were given.
LLD_TEST(the_number_and_text_reach_the_vendor_unchanged) {
    fake_vendor::reset(0);  // a clean start: no messages recorded, and return 0 from now on
    SmsNotifier notifier;

    LLD_CHECK(notifier.send("+15550100", "Hi Asha") == SendResult::sent);

    LLD_CHECK_EQ(fake_vendor::messages().size(), 1u);
    // at(0) checks the index: if no message was recorded, it throws std::out_of_range,
    // which the test runner catches and reports, instead of reading memory that is not there.
    LLD_CHECK_EQ(fake_vendor::messages().at(0).number, "+15550100");
    LLD_CHECK_EQ(fake_vendor::messages().at(0).text, "Hi Asha");
}

// Statuses 1 and 2: proves each maps to its SendResult. The notifier keeps no state, so
// creating it before reset() makes no difference; reset() sets the next status to return.
LLD_TEST(each_vendor_status_maps_to_a_send_result) {
    SmsNotifier notifier;
    fake_vendor::reset(1);
    LLD_CHECK(notifier.send("555", "hi") == SendResult::rejected);
    fake_vendor::reset(2);
    LLD_CHECK(notifier.send("+15550100", "hi") == SendResult::unavailable);
}

// A status the vendor reserves (7 here): proves the adapter's decision, "unavailable", so
// that the service will try again later rather than give up on the patient.
LLD_TEST(an_unknown_vendor_status_is_treated_as_worth_retrying) {
    fake_vendor::reset(7);
    SmsNotifier notifier;
    LLD_CHECK(notifier.send("+15550100", "hi") == SendResult::unavailable);
}
// [/snippet:link-seam-tests]
