// Step 1: kinds, templates, preferences, adapters, retries, and
// idempotency. Tests are named after the acceptance criteria on the
// CS-06 page.

#include <chrono>
#include <memory>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "adapters.hpp"
#include "catalog.hpp"
#include "clock.hpp"
#include "lld_test.hpp"
#include "notifier.hpp"
#include "preferences.hpp"
#include "providers.hpp"
#include "setup.hpp"

using namespace notify;
using namespace std::chrono;

namespace notify {
std::ostream& operator<<(std::ostream& out, Outcome outcome) { return out << to_string(outcome); }
std::ostream& operator<<(std::ostream& out, SendStatus status) { return out << static_cast<int>(status); }
}  // namespace notify

namespace {

const TimePoint start = sys_days{year{2026} / 3 / 2} + 9h;

std::vector<std::unique_ptr<Sender>> real_senders(acme_mail::Client& mail, textly::Gateway& texts,
                                                  pushy::Api& push) {
    std::vector<std::unique_ptr<Sender>> senders;
    senders.push_back(std::make_unique<EmailSender>(mail, "shop@example.com"));
    senders.push_back(std::make_unique<SmsSender>(texts));
    senders.push_back(std::make_unique<PushSender>(push));
    return senders;
}

// [snippet:world]
// Everything a test needs, declared in the order the notifier needs it:
// each object is made before the objects that refer to it, and destroyed
// after them.
//
// Members are built in the order they are declared, and destroyed in
// the reverse order, so the notifier (last) goes first, while
// everything it points to still exists. A fresh World per test means
// no test can see another's messages or records.
struct World {
    ManualClock clock{start};  // start: 2 March 2026, 09:00 UTC, defined above
    acme_mail::Client mail;
    textly::Gateway texts;
    pushy::Api push;
    Catalog catalog = shop_catalog();  // not const: ac_1_3 adds a kind to it
    Preferences preferences;
    // real_senders (above) makes the three real adapters around the fakes.
    Notifier notifier{catalog, preferences, clock, RetryPolicy{}, real_senders(mail, texts, push)};

    // The body runs after every member is made. The notifier reads
    // preferences only when asked, so setting the contact now is fine.
    World() { preferences.set_contact("u-7", {"robin@example.com", "+15550100", "device-7"}); }
};

// Three ready-made notifications for Robin (user u-7). Each takes the id
// as an argument with a default, so a test can make a second, different
// notification of the same kind: shipped("order-2-shipped").
Notification shipped(std::string id = "order-1001-shipped") {
    return {std::move(id), "u-7", "order-shipped",
            {{"name", "Robin"}, {"order", "1001"}, {"tracking", "https://t.example/1001"}}};
}
Notification payment(std::string id = "order-1002-payment") {
    return {std::move(id), "u-7", "payment-failed", {{"name", "Robin"}, {"order", "1002"}}};
}
Notification reset(std::string id = "reset-88") { return {std::move(id), "u-7", "password-reset", {{"code", "493817"}}}; }
// [/snippet:world]

}  // namespace

// [snippet:basic-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a
// failure if the condition is false; LLD_CHECK_EQ(actual, expected)
// does the same for actual == expected and prints both values when they
// differ (the operator<< functions at the top of this file let it print
// an Outcome or a SendStatus); LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type. They come from the site's
// small test header, lld_test.hpp. std::size_t{2} writes 2 with the type that size()
// returns, so the comparison is between two values of one type.
//
// order-shipped goes by email and push: one Delivery each, in that
// order, and each fake provider received one message.
LLD_TEST(ac_1_1_a_notification_goes_out_on_every_channel_of_its_kind) {
    World w;
    const std::vector<Delivery> got = w.notifier.notify(shipped());
    LLD_CHECK_EQ(got.size(), std::size_t{2});
    LLD_CHECK(got[0].channel == Channel::email && got[0].outcome == Outcome::sent);
    LLD_CHECK(got[1].channel == Channel::push && got[1].outcome == Outcome::sent);
    LLD_CHECK_EQ(w.mail.delivered().size(), std::size_t{1});
    LLD_CHECK_EQ(w.push.delivered().size(), std::size_t{1});
    LLD_CHECK(w.texts.delivered().empty());  // order-shipped has no SMS
}

// What the providers received is the template text with each {field}
// replaced by the notification's value.
LLD_TEST(ac_1_2_the_templates_are_filled_from_the_fields) {
    World w;
    static_cast<void>(w.notifier.notify(shipped()));
    const acme_mail::Envelope& email = w.mail.delivered().at(0);  // at(0): the first, checked
    LLD_CHECK_EQ(email.subject, std::string("Your order 1001 has shipped"));
    LLD_CHECK_EQ(email.text, std::string("Hi Robin, order 1001 is on its way. Track it at https://t.example/1001."));
    LLD_CHECK_EQ(w.push.delivered().at(0).title, std::string("Order shipped"));
    LLD_CHECK_EQ(w.push.delivered().at(0).body, std::string("1001 is on its way"));
}

// A notification missing a field throws, and leaves no trace: nothing
// sent, nothing recorded. Then the same id, with the field, goes out.
LLD_TEST(ac_1_3_a_missing_field_fails_the_whole_call_and_sends_nothing) {
    World w;
    // Only the push, the last channel, needs {points}: the email would
    // render, and must still not be sent.
    w.catalog.add({"points-earned",
                   false,
                   {{Channel::email, {Template("Points for {order}"), Template("Hi {name}, thanks for {order}.")}},
                    {Channel::push, {Template("Points"), Template("You earned {points} points")}}}});
    Notification n{"order-1001-points", "u-7", "points-earned", {{"name", "Robin"}, {"order", "1001"}}};
    LLD_CHECK_THROWS(w.notifier.notify(n), std::invalid_argument);
    LLD_CHECK(w.mail.delivered().empty() && w.push.delivered().empty());
    LLD_CHECK(w.notifier.find(n.id, Channel::email) == nullptr);  // nothing recorded
    n.fields["points"] = "40";  // the caller fixes the field and calls again with the same id
    const std::vector<Delivery> fixed = w.notifier.notify(n);
    LLD_CHECK_EQ(fixed.at(0).outcome, Outcome::sent);  // not a duplicate
    LLD_CHECK_EQ(w.push.delivered().at(0).body, std::string("You earned 40 points"));
}

// Three bad calls, each refused with std::invalid_argument before any
// message is sent.
LLD_TEST(ac_1_4_an_unknown_kind_an_empty_id_or_no_user_is_an_error) {
    World w;
    Notification n = shipped();
    n.kind = "order-lost";
    LLD_CHECK_THROWS(w.notifier.notify(n), std::invalid_argument);
    LLD_CHECK_THROWS(w.notifier.notify(shipped("")), std::invalid_argument);
    n = shipped();
    n.user.clear();
    LLD_CHECK_THROWS(w.notifier.notify(n), std::invalid_argument);
    LLD_CHECK(w.mail.delivered().empty());
}

// payment-failed uses all three channels; each provider gets the
// matching part of Robin's Contact.
LLD_TEST(ac_1_5_each_channel_gets_its_own_address) {
    World w;
    static_cast<void>(w.notifier.notify(payment()));
    LLD_CHECK_EQ(w.mail.delivered().at(0).to, std::string("robin@example.com"));
    LLD_CHECK_EQ(w.texts.delivered().at(0).number, std::string("+15550100"));
    LLD_CHECK_EQ(w.push.delivered().at(0).device, std::string("device-7"));
}

// A value that looks like a placeholder is copied as plain text.
LLD_TEST(ac_1_6_a_field_value_is_never_expanded_again) {
    World w;
    Notification n = shipped();
    n.fields["name"] = "{tracking}";  // text a user typed into their profile
    static_cast<void>(w.notifier.notify(n));
    LLD_CHECK_EQ(w.mail.delivered().at(0).text,
                 std::string("Hi {tracking}, order 1001 is on its way. Track it at https://t.example/1001."));
}
// [/snippet:basic-tests]

// [snippet:preference-tests]
// The payment-failed results are in channel order: at(0) email, at(1)
// sms, at(2) push. A skipped channel still gets a record, so support can
// see why nothing went.
LLD_TEST(ac_2_1_a_channel_the_user_turned_off_is_skipped_and_recorded) {
    World w;
    w.preferences.turn_off("u-7", "payment-failed", Channel::sms);
    const std::vector<Delivery> got = w.notifier.notify(payment());
    LLD_CHECK_EQ(got.at(1).outcome, Outcome::turned_off);
    LLD_CHECK(w.texts.delivered().empty());
    LLD_CHECK_EQ(w.notifier.find(payment().id, Channel::sms)->outcome, Outcome::turned_off);
    LLD_CHECK_EQ(got.at(0).outcome, Outcome::sent);  // the other channels still go
    LLD_CHECK_EQ(got.at(2).outcome, Outcome::sent);
}

// password-reset is required, so turning off its SMS has no effect:
// at(1), the text, is still sent.
LLD_TEST(ac_2_2_a_required_kind_is_sent_even_when_turned_off) {
    World w;
    w.preferences.turn_off("u-7", "password-reset", Channel::sms);
    const std::vector<Delivery> got = w.notifier.notify(reset());
    LLD_CHECK_EQ(got.at(1).outcome, Outcome::sent);
    LLD_CHECK_EQ(w.texts.delivered().size(), std::size_t{1});
}

LLD_TEST(ac_2_3_a_channel_without_an_address_is_skipped_and_recorded) {
    World w;
    w.preferences.set_contact("u-7", {"robin@example.com", "", ""});  // no phone, no app
    const std::vector<Delivery> got = w.notifier.notify(payment());
    LLD_CHECK_EQ(got.at(0).outcome, Outcome::sent);
    LLD_CHECK_EQ(got.at(1).outcome, Outcome::no_address);
    LLD_CHECK_EQ(got.at(2).outcome, Outcome::no_address);
    LLD_CHECK(w.texts.delivered().empty() && w.push.delivered().empty());
}

// A user the preferences have never heard of: contact() is nullptr, so
// every channel is no_address, and the loop checks each one.
LLD_TEST(ac_2_4_a_user_without_contact_details_gets_nothing) {
    World w;
    Notification n = shipped();
    n.user = "u-unknown";
    for (const Delivery& d : w.notifier.notify(n)) LLD_CHECK_EQ(d.outcome, Outcome::no_address);
    LLD_CHECK(w.mail.delivered().empty() && w.push.delivered().empty());
}

// turn_on undoes turn_off, so the text goes again.
LLD_TEST(ac_2_5_a_channel_turned_back_on_is_sent_again) {
    World w;
    w.preferences.turn_off("u-7", "payment-failed", Channel::sms);
    w.preferences.turn_on("u-7", "payment-failed", Channel::sms);
    const std::vector<Delivery> got = w.notifier.notify(payment());
    LLD_CHECK_EQ(got.at(1).outcome, Outcome::sent);
}
// [/snippet:preference-tests]

// [snippet:adapter-tests]
// Each adapter on its own, with no notifier: fail_next makes the fake's
// next call fail in a chosen way, and the test checks the SendStatus the
// adapter turns it into. With no failure queued, the fake accepts.
LLD_TEST(ac_3_1_email_statuses_become_results) {
    acme_mail::Client mail;
    EmailSender sender(mail, "shop@example.com");
    // {id, channel, to, subject, body}, in Message's member order.
    const Message m{"n-1", Channel::email, "robin@example.com", "Hi", "Body"};
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::sent);
    for (const int status : {429, 503, 504}) {  // each code that may work later
        mail.fail_next(status);
        LLD_CHECK_EQ(sender.send(m).status, SendStatus::retry_later);
    }
    mail.fail_next(400);
    const SendResult rejected = sender.send(m);
    LLD_CHECK_EQ(rejected.status, SendStatus::rejected);
    LLD_CHECK_EQ(rejected.detail, std::string("status 400"));
}

LLD_TEST(ac_3_2_sms_errors_become_results) {
    textly::Gateway texts;
    SmsSender sender(texts);
    const Message m{"n-1", Channel::sms, "+15550100", "", "Body"};
    texts.fail_next("busy", true);  // the gateway throws a retryable textly::Error
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::retry_later);
    texts.fail_next("not a mobile number", false);
    const SendResult rejected = sender.send(m);
    LLD_CHECK_EQ(rejected.status, SendStatus::rejected);
    LLD_CHECK_EQ(rejected.detail, std::string("not a mobile number"));
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::sent);  // no failure queued: accepted
}

LLD_TEST(ac_3_3_push_results_become_results) {
    pushy::Api push;
    PushSender sender(push);
    const Message m{"n-1", Channel::push, "device-7", "Title", "Body"};
    push.fail_next(pushy::Result::unavailable);
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::retry_later);
    push.fail_next(pushy::Result::unregistered_device);
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::rejected);
    LLD_CHECK_EQ(sender.send(m).status, SendStatus::sent);
    LLD_CHECK_EQ(push.delivered().size(), std::size_t{1});  // only the accepted push arrived
}

// Through the notifier this time: the envelope's dedupe key is the
// notification's id.
LLD_TEST(ac_3_4_an_email_carries_the_notification_id_as_its_dedupe_key) {
    World w;
    static_cast<void>(w.notifier.notify(shipped()));
    LLD_CHECK_EQ(w.mail.delivered().at(0).dedupe_key, std::string("order-1001-shipped"));
}
// [/snippet:adapter-tests]

// A sender that throws on its first call, as a careless adapter might.
class ThrowingSender final : public Sender {
public:
    [[nodiscard]] Channel channel() const noexcept override { return Channel::push; }
    [[nodiscard]] SendResult send(const Message&) override {
        if (++calls_ == 1) throw std::runtime_error("socket closed");
        return {SendStatus::sent, ""};
    }

private:
    int calls_ = 0;
};

// [snippet:retry-tests]
// The push fails once at 09:00. Its retry is due at 09:00:30, so at
// 09:00:29 run_due makes no attempt and at 09:00:30 it makes one, which
// is accepted. w.clock.advance moves the fake clock; nothing sleeps.
LLD_TEST(ac_4_1_a_failure_that_may_pass_is_retried_after_the_backoff) {
    World w;
    w.push.fail_next(pushy::Result::unavailable);
    const std::vector<Delivery> first = w.notifier.notify(shipped());
    LLD_CHECK_EQ(first.at(1).outcome, Outcome::pending);
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{1});
    w.clock.advance(29s);
    LLD_CHECK_EQ(w.notifier.run_due(), std::size_t{0});  // not yet
    w.clock.advance(1s);
    LLD_CHECK_EQ(w.notifier.run_due(), std::size_t{1});
    const Delivery* push = w.notifier.find("order-1001-shipped", Channel::push);
    LLD_CHECK_EQ(push->outcome, Outcome::sent);
    LLD_CHECK_EQ(push->attempts, 2);
    LLD_CHECK(push->updated == start + 30s);
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{0});
}

// backoff on its own, with the default policy: 30 s doubling each
// time, never above 600 s.
LLD_TEST(ac_4_2_the_backoff_doubles_up_to_a_limit) {
    const RetryPolicy policy{};
    LLD_CHECK(backoff(policy, 1) == 30s);
    LLD_CHECK(backoff(policy, 2) == 60s);
    LLD_CHECK(backoff(policy, 3) == 120s);
    LLD_CHECK(backoff(policy, 5) == 480s);
    LLD_CHECK(backoff(policy, 6) == 600s);  // capped
    LLD_CHECK(backoff(policy, 1000) == 600s);
}

// Four failures queued, so all four attempts fail. Each wait (30 s,
// 60 s, 120 s) is checked one second early (no attempt) and on time
// (one attempt). After the fourth, the delivery has failed for good.
LLD_TEST(ac_4_3_after_the_last_attempt_the_delivery_fails_with_the_reason) {
    World w;
    for (int i = 0; i < 4; ++i) w.push.fail_next(pushy::Result::unavailable);
    static_cast<void>(w.notifier.notify(shipped()));
    for (const seconds wait : {30s, 60s, 120s}) {
        w.clock.advance(wait - 1s);
        LLD_CHECK_EQ(w.notifier.run_due(), std::size_t{0});  // not a second early
        w.clock.advance(1s);
        LLD_CHECK_EQ(w.notifier.run_due(), std::size_t{1});
    }
    const Delivery* push = w.notifier.find("order-1001-shipped", Channel::push);
    LLD_CHECK_EQ(push->outcome, Outcome::failed);
    LLD_CHECK_EQ(push->attempts, 4);
    LLD_CHECK_EQ(push->detail, std::string("gave up after 4 attempts: push service unavailable"));
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{0});
    LLD_CHECK(w.push.delivered().empty());
}

// "Never works" ends the delivery at once: failed, nothing scheduled.
LLD_TEST(ac_4_4_a_rejected_message_is_not_retried) {
    World w;
    w.push.fail_next(pushy::Result::unregistered_device);
    const Delivery push = w.notifier.notify(shipped()).at(1);
    LLD_CHECK_EQ(push.outcome, Outcome::failed);
    LLD_CHECK_EQ(push.detail, std::string("device not registered"));
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{0});
}

// A notifier built by hand, so that its push sender is the
// ThrowingSender above (it throws on its first call only). Robin has no
// email address here, so only the push is attempted. The exception
// becomes a retry, and the retry is sent.
LLD_TEST(ac_4_5_a_sender_that_throws_is_retried) {
    ManualClock clock(start);
    const Catalog catalog = shop_catalog();
    Preferences preferences;
    preferences.set_contact("u-7", {"", "", "device-7"});
    std::vector<std::unique_ptr<Sender>> senders;
    senders.push_back(std::make_unique<ThrowingSender>());
    acme_mail::Client mail;
    senders.push_back(std::make_unique<EmailSender>(mail, "shop@example.com"));
    Notifier notifier(catalog, preferences, clock, RetryPolicy{}, std::move(senders));
    const Delivery push = notifier.notify(shipped()).at(1);
    LLD_CHECK_EQ(push.outcome, Outcome::pending);
    LLD_CHECK_EQ(push.detail, std::string("socket closed"));  // the exception's what()
    clock.advance(30s);
    static_cast<void>(notifier.run_due());
    LLD_CHECK_EQ(notifier.find("order-1001-shipped", Channel::push)->outcome, Outcome::sent);
}

// The email is rejected (400); the text and push still go.
LLD_TEST(ac_4_6_one_channel_failing_does_not_stop_the_others) {
    World w;
    w.mail.fail_next(400);
    const std::vector<Delivery> got = w.notifier.notify(payment());
    LLD_CHECK_EQ(got.at(0).outcome, Outcome::failed);
    LLD_CHECK_EQ(got.at(1).outcome, Outcome::sent);
    LLD_CHECK_EQ(got.at(2).outcome, Outcome::sent);
}
// [/snippet:retry-tests]

// [snippet:idempotency-tests]
// The same id twice: the second call reports duplicate on each channel,
// with what the first call led to, and the providers got one each.
LLD_TEST(ac_5_1_the_same_notification_twice_is_sent_once_per_channel) {
    World w;
    static_cast<void>(w.notifier.notify(shipped()));
    const std::vector<Delivery> again = w.notifier.notify(shipped());
    LLD_CHECK_EQ(again.at(0).outcome, Outcome::duplicate);
    LLD_CHECK_EQ(again.at(0).detail, std::string("already sent"));
    LLD_CHECK_EQ(again.at(1).outcome, Outcome::duplicate);
    LLD_CHECK_EQ(w.mail.delivered().size(), std::size_t{1});
    LLD_CHECK_EQ(w.push.delivered().size(), std::size_t{1});
    LLD_CHECK_EQ(w.notifier.find("order-1001-shipped", Channel::email)->outcome, Outcome::sent);  // unchanged
}

// A repeat arrives while the push waits for its retry. It must not add
// a second entry to the schedule: after the retry, nothing is pending
// and exactly one push arrived.
LLD_TEST(ac_5_2_a_repeat_while_a_retry_waits_sends_nothing_new) {
    World w;
    w.push.fail_next(pushy::Result::unavailable);
    static_cast<void>(w.notifier.notify(shipped()));
    const Delivery again = w.notifier.notify(shipped()).at(1);
    LLD_CHECK_EQ(again.outcome, Outcome::duplicate);
    LLD_CHECK_EQ(again.detail, std::string("already pending"));
    w.clock.advance(30s);
    static_cast<void>(w.notifier.run_due());
    LLD_CHECK_EQ(w.push.delivered().size(), std::size_t{1});
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{0});
}

// fail_next(504, true): the fake delivers the email and still answers
// 504, like a reply lost on the way back. The notifier retries, and the
// provider drops the repeat because it has the same dedupe key.
LLD_TEST(ac_5_3_an_email_whose_reply_was_lost_arrives_once) {
    World w;
    w.mail.fail_next(504, true);  // delivered, but the reply never came back
    const std::vector<Delivery> first = w.notifier.notify(shipped());
    LLD_CHECK_EQ(first.at(0).outcome, Outcome::pending);
    w.clock.advance(30s);
    static_cast<void>(w.notifier.run_due());
    LLD_CHECK_EQ(w.notifier.find("order-1001-shipped", Channel::email)->outcome, Outcome::sent);
    LLD_CHECK_EQ(w.mail.delivered().size(), std::size_t{1});  // the provider dropped the repeat
}

// The same lost reply for a text: fail_next(what, retryable, delivered
// anyway). textly has no dedupe key, so the retry is a second text.
LLD_TEST(ac_5_4_an_sms_whose_reply_was_lost_arrives_twice) {
    World w;
    w.texts.fail_next("timed out", true, true);  // delivered, but the reply never came back
    static_cast<void>(w.notifier.notify(payment()));
    w.clock.advance(30s);
    static_cast<void>(w.notifier.run_due());
    LLD_CHECK_EQ(w.notifier.find("order-1002-payment", Channel::sms)->outcome, Outcome::sent);
    // This provider has no dedupe key, so the user gets the text twice.
    // The test pins down the limit; it is not a goal.
    LLD_CHECK_EQ(w.texts.delivered().size(), std::size_t{2});
}
// [/snippet:idempotency-tests]

// [snippet:setup-tests]
LLD_TEST(ac_6_1_the_notifier_checks_its_senders_and_its_retry_policy) {
    ManualClock clock(start);
    const Catalog catalog = shop_catalog();
    const Preferences preferences;
    acme_mail::Client mail;
    // A lambda that builds a Notifier from a policy and senders, so each
    // check below names only what it changes. [&] captures the clock,
    // catalog, and preferences by reference: the lambda uses these
    // objects themselves, not copies.
    const auto make = [&](RetryPolicy retry, std::vector<std::unique_ptr<Sender>> senders) {
        return Notifier(catalog, preferences, clock, retry, std::move(senders));
    };
    // In the calls, a bare {} is a default RetryPolicy, or an empty list
    // of senders; {0, 30s, 600s} is {max_attempts, first_delay, max_delay}.
    std::vector<std::unique_ptr<Sender>> with_null;
    with_null.push_back(nullptr);  // a unique_ptr that owns nothing
    LLD_CHECK_THROWS(make({}, std::move(with_null)), std::invalid_argument);
    std::vector<std::unique_ptr<Sender>> twice;
    twice.push_back(std::make_unique<EmailSender>(mail, "a@example.com"));
    twice.push_back(std::make_unique<EmailSender>(mail, "b@example.com"));
    LLD_CHECK_THROWS(make({}, std::move(twice)), std::invalid_argument);
    LLD_CHECK_THROWS(make({0, 30s, 600s}, {}), std::invalid_argument);
    LLD_CHECK_THROWS(make({4, 0s, 600s}, {}), std::invalid_argument);
    LLD_CHECK_THROWS(make({4, 30s, 10s}, {}), std::invalid_argument);
}

// Only an email sender. order-shipped also needs push, so notify throws
// in its first loop, before the email is sent.
LLD_TEST(ac_6_2_a_kind_on_a_channel_with_no_sender_is_an_error) {
    ManualClock clock(start);
    const Catalog catalog = shop_catalog();
    Preferences preferences;
    preferences.set_contact("u-7", {"robin@example.com", "+15550100", "device-7"});
    acme_mail::Client mail;
    std::vector<std::unique_ptr<Sender>> senders;
    senders.push_back(std::make_unique<EmailSender>(mail, "shop@example.com"));
    Notifier notifier(catalog, preferences, clock, RetryPolicy{}, std::move(senders));
    LLD_CHECK_THROWS(notifier.notify(shipped()), std::invalid_argument);  // no push sender
    LLD_CHECK(mail.delivered().empty());                                  // and no email either
}

// Bad templates (unclosed, a lone '}', no name, a space in the name),
// then bad kinds: a name already in the catalog, no channels, no name,
// and an SMS with a subject. A refused kind is not added.
LLD_TEST(ac_6_3_the_catalog_rejects_bad_kinds_and_templates) {
    LLD_CHECK_THROWS(Template("Hi {name"), std::invalid_argument);
    LLD_CHECK_THROWS(Template("Hi name}"), std::invalid_argument);
    LLD_CHECK_THROWS(Template("Hi {}"), std::invalid_argument);
    LLD_CHECK_THROWS(Template("Hi {first name}"), std::invalid_argument);
    Catalog catalog = shop_catalog();
    LLD_CHECK_THROWS(catalog.add({"order-shipped", false, {{Channel::email, {Template("a"), Template("b")}}}}),
                     std::invalid_argument);
    LLD_CHECK_THROWS(catalog.add({"empty", false, {}}), std::invalid_argument);
    LLD_CHECK_THROWS(catalog.add({"", false, {{Channel::email, {Template("a"), Template("b")}}}}),
                     std::invalid_argument);
    LLD_CHECK_THROWS(catalog.add({"texted", false, {{Channel::sms, {Template("subject"), Template("b")}}}}),
                     std::invalid_argument);
    LLD_CHECK(catalog.find("order-shipped") != nullptr);
    LLD_CHECK(catalog.find("texted") == nullptr);
}
// [/snippet:setup-tests]

// [snippet:random-test]
// 3,000 random steps: notifications (often repeats), provider failures of
// both kinds, and time passing. Then time runs on until nothing is
// pending. Whatever the order, every delivery ends sent or failed, each
// sent delivery reached its provider exactly once, and nothing went out
// for a delivery that was not sent. Fixed seed, so a failure repeats.
LLD_TEST(inv_every_delivery_ends_once_whatever_fails) {
    World w;
    std::mt19937 random(2026);  // a standard pseudo-random generator, seeded with 2026
    // pick(n) is a whole number from 0 to n - 1. random() gives an
    // unsigned number; % n keeps the remainder after dividing by n.
    const auto pick = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    int duplicates = 0;
    for (int step = 0; step < 3000; ++step) {
        // One of six actions: queue a failure on one of the three
        // providers (cases 0 to 2; each picks retryable or not), move time
        // up to 119 s and run the schedule (3), or notify (4 and 5, so
        // about a third of the steps).
        switch (pick(6)) {
            case 0: w.mail.fail_next(pick(2) == 0 ? 503 : 400); break;
            case 1: w.texts.fail_next("busy", pick(2) == 0); break;
            case 2: w.push.fail_next(pick(2) == 0 ? pushy::Result::unavailable : pushy::Result::unregistered_device); break;
            case 3: w.clock.advance(seconds{pick(120)}); static_cast<void>(w.notifier.run_due()); break;
            default: {
                // Only 400 ids, so the same id comes up again and again.
                const std::string id = "event-" + std::to_string(pick(400));
                for (const Delivery& d : w.notifier.notify(pick(2) == 0 ? shipped(id) : payment(id))) {
                    if (d.outcome == Outcome::duplicate) ++duplicates;
                }
            }
        }
    }
    // Then let time run in 600 s steps (the longest wait) until nothing is
    // pending; 100 steps is far more than four attempts need.
    for (int i = 0; i < 100 && w.notifier.pending() > 0; ++i) {
        w.clock.advance(600s);
        static_cast<void>(w.notifier.run_due());
    }
    LLD_CHECK_EQ(w.notifier.pending(), std::size_t{0});
    LLD_CHECK(duplicates > 100);  // the run really did repeat notifications

    // Count the final records per channel. static_cast<int>(c) turns
    // email, sms, push into 0, 1, 2, the index into sent.
    std::size_t sent[3] = {0, 0, 0};
    int failed = 0;
    for (int n = 0; n < 400; ++n) {
        for (const Channel c : {Channel::email, Channel::sms, Channel::push}) {
            const Delivery* d = w.notifier.find("event-" + std::to_string(n), c);
            if (d == nullptr) continue;
            LLD_CHECK(d->outcome == Outcome::sent || d->outcome == Outcome::failed);
            LLD_CHECK(d->attempts >= 1 && d->attempts <= RetryPolicy{}.max_attempts);
            if (d->outcome == Outcome::sent) ++sent[static_cast<int>(c)];
            if (d->outcome == Outcome::failed) ++failed;
        }
    }
    LLD_CHECK(failed > 50);  // and failures of both kinds happened
    // What each fake delivered must equal the number of sent records on
    // its channel. A duplicate that went out, or a sent record whose
    // message never arrived, would break one of these.
    LLD_CHECK_EQ(w.mail.delivered().size(), sent[0]);
    LLD_CHECK_EQ(w.texts.delivered().size(), sent[1]);
    LLD_CHECK_EQ(w.push.delivered().size(), sent[2]);
}
// [/snippet:random-test]
