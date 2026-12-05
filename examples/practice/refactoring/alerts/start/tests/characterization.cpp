// PRC-08 task 4: characterization tests. They use only what callers use:
// the three factory functions, describe, priority, channel, and
// channel_name. They never read or set the fields of an Alert, so the
// solution may change what an Alert is. The same file is built against
// start/ and against solution/.
#include "alerts.hpp"
#include "lld_test.hpp"

#include <string>

using namespace prc_refactor_alerts;

LLD_TEST(describes_each_kind) {
    LLD_CHECK_EQ(describe(low_balance_alert("acc-1", 4210, 5000)),
                 std::string("acc-1: balance 42 is below 50"));
    LLD_CHECK_EQ(describe(large_payment_alert("acc-2", 250000, "Garage Ltd")),
                 std::string("acc-2: payment of 2500 to Garage Ltd"));
    LLD_CHECK_EQ(describe(new_device_alert("acc-3", "Pixel 9", "Leeds")),
                 std::string("acc-3: sign-in from Pixel 9 in Leeds"));
}

LLD_TEST(pounds_round_toward_zero_even_when_overdrawn) {
    // Odd but current behaviour: 50 pence overdrawn shows as a balance of 0.
    // A characterization test pins it; changing it is a separate decision.
    LLD_CHECK_EQ(describe(low_balance_alert("acc-1", -50, 100)),
                 std::string("acc-1: balance 0 is below 1"));
    LLD_CHECK_EQ(describe(low_balance_alert("acc-1", -2050, 0)),
                 std::string("acc-1: balance -20 is below 0"));
}

LLD_TEST(priority_rules) {
    LLD_CHECK_EQ(priority(low_balance_alert("a", 0, 5000)), 2);
    LLD_CHECK_EQ(priority(low_balance_alert("a", -1, 5000)), 3);
    LLD_CHECK_EQ(priority(large_payment_alert("a", 99999, "x")), 1);
    LLD_CHECK_EQ(priority(large_payment_alert("a", 100000, "x")), 3);
    LLD_CHECK_EQ(priority(new_device_alert("a", "d", "c")), 3);
}

LLD_TEST(urgent_alerts_go_by_sms_and_others_by_their_usual_channel) {
    LLD_CHECK(channel(low_balance_alert("a", 10, 5000)) == Channel::email);
    LLD_CHECK(channel(low_balance_alert("a", -10, 5000)) == Channel::sms);
    LLD_CHECK(channel(large_payment_alert("a", 5000, "x")) == Channel::push);
    LLD_CHECK(channel(large_payment_alert("a", 200000, "x")) == Channel::sms);
    LLD_CHECK(channel(new_device_alert("a", "d", "c")) == Channel::sms);
}

LLD_TEST(channel_names) {
    LLD_CHECK_EQ(channel_name(Channel::email), std::string("email"));
    LLD_CHECK_EQ(channel_name(Channel::sms), std::string("sms"));
    LLD_CHECK_EQ(channel_name(Channel::push), std::string("push"));
}
