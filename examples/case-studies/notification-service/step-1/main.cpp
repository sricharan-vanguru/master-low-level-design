// A shop's notifications, against fake providers and a manual clock, so
// that the output is exact. One push fails and is retried, a caller
// repeats a notification, a user has turned a channel off, and a
// required kind ignores that.

#include <chrono>
#include <iostream>
#include <memory>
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

}  // namespace

int main() {
    // [snippet:demo]
    // The composition root: it owns every object, and declares each one
    // before the objects that refer to it.
    // 2 March 2026 at 09:00 UTC: year{2026} / 3 / 2 is a calendar date,
    // sys_days turns it into that day's midnight, and + 9h adds the time.
    ManualClock clock(sys_days{year{2026} / 3 / 2} + 9h);
    acme_mail::Client mail;
    textly::Gateway texts;
    pushy::Api push;
    const Catalog catalog = shop_catalog();
    Preferences preferences;
    // {email, phone, device}, in Contact's member order.
    preferences.set_contact("u-7", {"robin@example.com", "+15550100", "device-7"});
    preferences.turn_off("u-7", "payment-failed", Channel::sms);
    preferences.turn_off("u-7", "password-reset", Channel::sms);

    // The adapters are made on the heap with std::make_unique and owned
    // by unique_ptrs; each refers to a fake client declared above.
    std::vector<std::unique_ptr<Sender>> senders;
    senders.push_back(std::make_unique<EmailSender>(mail, "shop@example.com"));
    senders.push_back(std::make_unique<SmsSender>(texts));
    senders.push_back(std::make_unique<PushSender>(push));
    // RetryPolicy{} is the default policy. std::move hands the senders to
    // the notifier, which now owns them; `senders` is left empty.
    Notifier notifier(catalog, preferences, clock, RetryPolicy{}, std::move(senders));

    const Notification shipped{"order-1001-shipped", "u-7", "order-shipped",
                               {{"name", "Robin"}, {"order", "1001"}, {"tracking", "https://t.example/1001"}}};
    push.fail_next(pushy::Result::unavailable);  // the next push fails, as if the service were down
    std::cout << "order shipped:\n";
    print(notifier.notify(shipped));  // print shows each Delivery on one line

    std::cout << "the caller is unsure, and sends it again:\n";
    print(notifier.notify(shipped));

    clock.advance(30s);
    std::cout << "30 s later, " << notifier.run_due() << " retry is due:\n";
    // find returns a pointer to the stored Delivery; * reads it, and the
    // braces make a one-element vector of (a copy of) it for print.
    print({*notifier.find("order-1001-shipped", Channel::push)});

    std::cout << "payment failed:\n";
    print(notifier.notify({"order-1002-payment", "u-7", "payment-failed", {{"name", "Robin"}, {"order", "1002"}}}));

    std::cout << "password reset (required):\n";
    print(notifier.notify({"reset-88", "u-7", "password-reset", {{"code", "493817"}}}));

    std::cout << "providers delivered: " << mail.delivered().size() << " emails, " << texts.delivered().size()
              << " text, " << push.delivered().size() << " pushes\n";
    // [/snippet:demo]
}
