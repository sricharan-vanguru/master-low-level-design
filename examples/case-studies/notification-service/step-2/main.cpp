// The shop from step 1, with quiet hours and a rate limit. Robin lives at
// UTC-5 and has quiet hours from 22:00 to 07:00, and texts are limited
// to three an hour. The times printed are Robin's.

#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "adapters.hpp"
#include "clock.hpp"
#include "notifier.hpp"
#include "preferences.hpp"
#include "providers.hpp"
#include "setup.hpp"

using namespace notify;
using namespace std::chrono;

namespace {

void print(const std::vector<Delivery>& deliveries) {
    for (const Delivery& d : deliveries) {
        std::cout << "  " << to_string(d.channel) << ": " << to_string(d.outcome);
        if (d.attempts > 0) std::cout << " after " << d.attempts << (d.attempts == 1 ? " attempt" : " attempts");
        if (!d.detail.empty()) std::cout << " (" << d.detail << ')';
        std::cout << '\n';
    }
}

// "07:10" for a time at the given offset from UTC.
std::string time_there(TimePoint at, minutes utc_offset) {
    const auto local = floor<minutes>(at + utc_offset);
    const minutes time_of_day = local - floor<days>(local);
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << time_of_day.count() / 60 << ':' << std::setw(2)
        << time_of_day.count() % 60;
    return out.str();
}

Notification payment(const std::string& order) {
    return {"order-" + order + "-payment", "u-7", "payment-failed", {{"name", "Robin"}, {"order", order}}};
}

}  // namespace

int main() {
    // [snippet:demo]
    // The composition root, as in step 1: it owns every object, and
    // declares each one before the objects that refer to it. The clock
    // starts on 2 March 2026 at 09:00 UTC. Two helpers above main:
    // time_there prints a time on Robin's clock, and payment("1002")
    // makes a payment-failed notification for Robin and that order.
    ManualClock clock(sys_days{year{2026} / 3 / 2} + 9h);  // 04:00 for Robin
    acme_mail::Client mail;
    textly::Gateway texts;
    pushy::Api push;
    const Catalog catalog = shop_catalog();
    Preferences preferences;
    preferences.set_contact("u-7", {"robin@example.com", "+15550100", "device-7"});
    const minutes offset = -5h;
    preferences.set_quiet_hours("u-7", {22h, 7h, offset});  // 22:00 to 07:00, Robin's time

    std::vector<std::unique_ptr<Sender>> senders;
    senders.push_back(std::make_unique<EmailSender>(mail, "shop@example.com"));
    senders.push_back(std::make_unique<SmsSender>(texts));
    senders.push_back(std::make_unique<PushSender>(push));
    // The new argument is the RateLimits map: {{channel, {max, per}}}, so
    // at most three texts an hour; email and push have no limit.
    Notifier notifier(catalog, preferences, clock, RetryPolicy{}, {{Channel::sms, {3, 1h}}}, std::move(senders));

    std::cout << time_there(clock.now(), offset) << ", payment failed:\n";
    print(notifier.notify(payment("1002")));

    std::cout << time_there(clock.now(), offset) << ", password reset (required):\n";
    print(notifier.notify({"reset-88", "u-7", "password-reset", {{"code", "493817"}}}));

    clock.advance(3h);
    std::cout << time_there(clock.now(), offset) << ", " << notifier.run_due() << " held deliveries go:\n";
    // Copies of the two stored Deliveries, read after run_due made the attempts.
    print({*notifier.find("order-1002-payment", Channel::sms), *notifier.find("order-1002-payment", Channel::push)});

    clock.advance(10min);
    std::cout << time_there(clock.now(), offset) << ", three more payments fail; the texts:\n";
    // .at(1) is the second Delivery, the text (the kind's channels are
    // email, sms, push, in that order).
    for (const char* order : {"1003", "1004", "1005"}) print({notifier.notify(payment(order)).at(1)});

    clock.advance(50min);
    std::cout << time_there(clock.now(), offset) << ", " << notifier.run_due() << " held delivery goes:\n";
    print({*notifier.find("order-1005-payment", Channel::sms)});

    std::cout << "providers delivered: " << mail.delivered().size() << " emails, " << texts.delivered().size()
              << " texts, " << push.delivered().size() << " pushes\n";
    // [/snippet:demo]
}
