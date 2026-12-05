#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "greeting.hpp"
#include "lld_test.hpp"
#include "overbuilt.hpp"
#include "sender.hpp"

namespace {
class RecordingSender final : public MessageSender {
public:
    void send(std::string_view address, std::string_view text) override {
        sent.push_back(std::string{address} + ": " + std::string{text});
    }
    std::vector<std::string> sent;
};
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) does the same
// for an equality and prints both values when they differ, and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.

// The three cases from the requirements: plural, singular, and no name.
// {"Kim", 14} builds a NewUser in place for the call.
LLD_TEST(the_message_names_the_user_and_the_trial) {
    LLD_CHECK(welcome_message({"Kim", 14}) == "Welcome, Kim! Your free trial lasts 14 days.");
    LLD_CHECK(welcome_message({"Lee", 1}) == "Welcome, Lee! Your free trial lasts 1 day.");
    LLD_CHECK(welcome_message({"", 30}) == "Welcome! Your free trial lasts 30 days.");
}

LLD_TEST(a_trial_shorter_than_a_day_is_refused) {
    LLD_CHECK_THROWS(welcome_message({"Kim", 0}), std::invalid_argument);
}

// The over-built version is not wrong: for every user, including a name
// with a space, it gives exactly the same text, and it refuses a 0-day
// trial in the same way.
LLD_TEST(both_versions_say_the_same_thing) {
    const overbuilt::GreetingService service = overbuilt::make_default_greeting_service();
    const std::vector<NewUser> users{{"Kim", 14}, {"Lee", 1}, {"", 30}, {"Ana Maria", 7}};
    for (const NewUser& user : users) {
        LLD_CHECK(service.greet({user.name, user.trial_days}) == welcome_message(user));
    }
    LLD_CHECK_THROWS(service.greet({"Kim", 0}), std::invalid_argument);
}

// RecordingSender (defined above this snippet) is a fake MessageSender: it
// keeps each "address: text" in a vector instead of sending it. The test
// checks the one message it recorded, then that an empty address throws
// and that the failed call added nothing, so the size is still 1.
// std::size_t{1} makes the expected value the same type as size().
LLD_TEST(the_welcome_goes_to_the_sender) {
    RecordingSender sender;
    send_welcome({"Kim", 14}, "kim@example.com", sender);
    LLD_CHECK(sender.sent == std::vector<std::string>{
                                 "kim@example.com: Welcome, Kim! Your free trial lasts 14 days."});
    LLD_CHECK_THROWS(send_welcome({"Kim", 14}, "", sender), std::invalid_argument);
    LLD_CHECK_EQ(sender.sent.size(), std::size_t{1});
}
// [/snippet:tests]
