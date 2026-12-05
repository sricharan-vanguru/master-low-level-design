// CPP-10 tests: each implementation keeps its own rules, the service depends
// only on the interface (a test double proves it), and the NVI base enforces
// the contract for every channel.
#include "checked_channel.hpp"
#include "notifier.hpp"

#include <lld_test.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

using lld::inheritance::EmailNotifier;
using lld::inheritance::LogChannel;
using lld::inheritance::Message;
using lld::inheritance::Notifier;
using lld::inheritance::ReminderService;
using lld::inheritance::SmsNotifier;

namespace {

// [snippet:double]
// A test double: a Notifier written for the test, which records calls and
// answers as told. ReminderService cannot tell it from a real channel.
// accept: what every send should answer. calls: where to count the calls,
// a pointer to an int the test owns, so the test can read the count after
// the service has taken ownership of the fake itself.
class FakeNotifier final : public Notifier {
public:
    explicit FakeNotifier(bool accept, int* calls) : accept_(accept), calls_(calls) {}
    // The parameter has no name because the fake never reads the message.
    bool send(const Message&) override {
        ++*calls_;  // *calls_ is the test's int; ++ adds one to it
        return accept_;
    }
    std::string_view channel() const noexcept override { return "fake"; }

private:
    bool accept_;
    int* calls_;  // non-owning; the test's counter outlives the service
};
// [/snippet:double]

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two differ and prints both; LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// Each channel accepts what it can deliver and refuses the rest. The SMS
// text is 161 'x' characters, one more than max_length. Only the first
// email was accepted, so the outbox holds exactly one message.
LLD_TEST(each_channel_applies_its_own_rules) {
    EmailNotifier email;
    SmsNotifier sms;
    LLD_CHECK(email.send({"ada@example.org", "hi"}));
    LLD_CHECK(!email.send({"+447700900123", "hi"}));
    LLD_CHECK(sms.send({"+447700900123", "hi"}));
    LLD_CHECK(!sms.send({"+447700900123", std::string(SmsNotifier::max_length + 1, 'x')}));
    LLD_CHECK_EQ(email.outbox().size(), std::size_t{1});
}

// Two fakes: the first refuses, the second accepts. The service must ask
// the first, move on to the second, stop there, and report "fake". Each
// counter ends at 1, proving each channel was asked exactly once. Passing
// nullptr (which converts to an empty unique_ptr) must throw.
LLD_TEST(the_service_tries_channels_in_order_through_the_interface) {
    int first_calls = 0;
    int second_calls = 0;
    ReminderService service;
    service.add_channel(std::make_unique<FakeNotifier>(false, &first_calls));
    service.add_channel(std::make_unique<FakeNotifier>(true, &second_calls));
    LLD_CHECK_EQ(service.remind({"anyone", "hi"}), std::string("fake"));
    LLD_CHECK_EQ(first_calls, 1);
    LLD_CHECK_EQ(second_calls, 1);
    LLD_CHECK_THROWS(service.add_channel(nullptr), std::invalid_argument);
}

// LogChannel's deliver accepts anything, so the empty-recipient refusal can
// only come from CheckedChannel::send. Only the good message is counted
// and logged.
LLD_TEST(the_nvi_base_checks_every_channel) {
    LogChannel log;
    LLD_CHECK(!log.send({"", "no recipient"}));  // rejected before deliver runs
    LLD_CHECK(log.send({"ada", "hi"}));
    LLD_CHECK_EQ(log.delivered(), 1);
    LLD_CHECK_EQ(log.lines().size(), std::size_t{1});
}

// static_assert checks a condition while compiling: if it is false, the
// file does not build, so these "tests" can never fail at run time. The
// std::is_..._v traits from <type_traits> answer yes/no questions about a
// type. (Notifier is not copy-constructible for two reasons: its copy
// constructor is protected, and an abstract class cannot be created at all.)
LLD_TEST(the_interface_cannot_be_copied_or_created_directly) {
    static_assert(std::is_abstract_v<Notifier>);
    static_assert(std::has_virtual_destructor_v<Notifier>);
    static_assert(!std::is_copy_constructible_v<Notifier>);  // copying is protected
    static_assert(std::is_copy_constructible_v<EmailNotifier>);
    static_assert(std::is_final_v<SmsNotifier>);
}
// [/snippet:tests]
