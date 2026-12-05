#include "doubles.hpp"
#include "memory_book.hpp"
#include "reminders.hpp"

#include <lld_test.hpp>

#include <chrono>
#include <string>
#include <vector>

using namespace std::chrono_literals;
using clinic::Appointment;
using clinic::MemoryBook;
using clinic::Minutes;
using clinic::ReminderService;
using clinic::reminder_text;
using clinic::RunReport;
using clinic::SendResult;
using clinic::testing::ManualClock;
using clinic::testing::MockNotifier;
using clinic::testing::RecordedWaits;
using clinic::testing::SpyNotifier;
using clinic::testing::StubNotifier;

namespace {
constexpr Minutes day = 24h;
constexpr Minutes eight_am = 8h;

void no_wait(std::chrono::milliseconds) {}
}  // namespace

// [snippet:text-tests]
// reminder_text is a pure function: no doubles needed.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if the condition
// is false; LLD_CHECK_EQ(actual, expected) records one if the two are not equal, and prints
// both. They come from the site's small test header, lld_test.hpp. A failed check does not
// stop the test: the remaining checks still run.
// `day` (24h) and `eight_am` (8h) are constants defined near the top of this file; 10h and
// 30min are std::chrono literals, so 10h + 30min is 630 minutes after the calendar began.
LLD_TEST(the_text_says_today_or_tomorrow_and_the_time) {
    // The fields, in order: id, patient, phone, start.
    const Appointment morning{1, "Asha", "+15550100", 10h + 30min};      // day 0, 10:30
    const Appointment next_day{2, "Ben", "+15550101", day + 7h + 5min};  // day 1, 07:05
    // "now" is 08:00 on day 0: the same day as Asha's, the day before Ben's.
    LLD_CHECK_EQ(reminder_text(morning, eight_am), "Hi Asha, your appointment is today at 10:30.");
    LLD_CHECK_EQ(reminder_text(next_day, eight_am),
                 "Hi Ben, your appointment is tomorrow at 07:05.");
}
// [/snippet:text-tests]

// [snippet:spy-tests]
// Sets up five appointments around the edges of the window [08:00 day 0, 08:00 day 1) and
// proves that exactly the three inside it are reminded. It also checks Asha's text.
LLD_TEST(everyone_with_an_appointment_in_the_next_24_hours_is_reminded) {
    MemoryBook book;  // the fake book
    book.book({1, "Asha", "+15550100", eight_am + 2h});
    book.book({2, "Ben", "+15550101", eight_am - 1min});         // a minute too early
    book.book({3, "Eve", "+15550104", eight_am});                 // first minute inside
    book.book({4, "Chidi", "+15550102", eight_am + day - 1min});  // last minute inside
    book.book({5, "Dana", "+15550103", eight_am + day});          // a minute too late
    ManualClock clock(eight_am);  // the fake clock says 08:00, day 0
    SpyNotifier notifier;         // no script: every send is "sent"
    // no_wait, defined near the top of this file, is a function that does nothing. Here the
    // network is never busy, so it is never called: it only fills the parameter (a dummy).
    ReminderService service(book, notifier, clock, no_wait);

    // The extra brackets around RunReport{3, 0, 0} are needed because a macro splits its
    // arguments at every comma that is not inside round brackets; braces do not protect them.
    LLD_CHECK_EQ(service.run(), (RunReport{3, 0, 0}));  // 3 sent, 0 rejected, 0 failed

    // Asha, Chidi, and Eve, sorted by phone number, as phones() returns them.
    const std::vector<std::string> expected{"+15550100", "+15550102", "+15550104"};
    LLD_CHECK(notifier.phones() == expected);
    LLD_CHECK_EQ(notifier.text_sent_to("+15550100"),
                 "Hi Asha, your appointment is today at 10:00.");
}

// One appointment, two runs an hour apart: proves the second run sends nothing more.
LLD_TEST(a_patient_is_reminded_only_once) {
    MemoryBook book;
    book.book({1, "Asha", "+15550100", eight_am + 2h});
    ManualClock clock(eight_am);
    SpyNotifier notifier;
    ReminderService service(book, notifier, clock, no_wait);

    // run() is [[nodiscard]]; static_cast<void> says "the report is ignored on purpose".
    static_cast<void>(service.run());  // 08:00: Asha is reminded
    clock.advance(1h);                 // now 09:00; Asha's 10:00 is still in the window
    LLD_CHECK_EQ(service.run(), (RunReport{0, 0, 0}));
    // 1u is an unsigned 1, to match the unsigned type size() returns.
    LLD_CHECK_EQ(notifier.calls.size(), 1u);
}

// Dana's appointment is 25 hours away at first: proves it is not reminded then, but is
// once the clock moves forward enough to bring it inside the window.
LLD_TEST(an_appointment_is_reminded_once_it_comes_within_24_hours) {
    MemoryBook book;
    book.book({1, "Dana", "+15550103", day + 9h});  // 09:00 on day 1
    ManualClock clock(eight_am);
    SpyNotifier notifier;
    ReminderService service(book, notifier, clock, no_wait);

    LLD_CHECK_EQ(service.run(), (RunReport{0, 0, 0}));  // window ends 08:00 day 1: not due yet
    clock.advance(2h);                                  // 10:00: window ends 10:00 day 1
    LLD_CHECK_EQ(service.run(), (RunReport{1, 0, 0}));
    LLD_CHECK_EQ(notifier.text_sent_to("+15550103"),
                 "Hi Dana, your appointment is tomorrow at 09:00.");
}

// The network is busy for the first three sends: proves the first run reports a failure,
// does not remember Asha as done, and the next run sends her reminder.
LLD_TEST(a_reminder_that_failed_is_sent_on_the_next_run) {
    MemoryBook book;
    book.book({1, "Asha", "+15550100", eight_am + 2h});
    ManualClock clock(eight_am);
    // The script: busy, busy, busy, then (script used up) sent for every later call.
    SpyNotifier notifier({SendResult::unavailable, SendResult::unavailable,
                          SendResult::unavailable});
    ReminderService service(book, notifier, clock, no_wait);  // 3 attempts per run (default)

    LLD_CHECK_EQ(service.run(), (RunReport{0, 0, 1}));  // all three attempts were busy
    clock.advance(15min);
    LLD_CHECK_EQ(service.run(), (RunReport{1, 0, 0}));  // the fourth send gets "sent"
    LLD_CHECK_EQ(notifier.calls.size(), 4u);  // three attempts, then one that worked
}
// [/snippet:spy-tests]

// [snippet:stub-test]
// The network is always busy: proves that one run makes 3 attempts with two waits between
// them, the second twice the first, and no wait after the last, and then reports a failure.
LLD_TEST(a_busy_network_means_two_growing_waits_then_a_failure) {
    MemoryBook book;
    book.book({1, "Asha", "+15550100", eight_am + 2h});
    ManualClock clock(eight_am);
    StubNotifier notifier(SendResult::unavailable);  // "busy", to every call
    // Declared before the service, so it is destroyed after it: the Sleeper the service
    // holds points at `waits`, and must never be used once `waits` is gone.
    RecordedWaits waits;
    ReminderService service(book, notifier, clock, waits.sleeper());

    LLD_CHECK_EQ(service.run(), (RunReport{0, 0, 1}));

    // 3 attempts: wait 100 ms after the first, 200 ms after the second, none after the third.
    const std::vector<std::chrono::milliseconds> expected{100ms, 200ms};
    LLD_CHECK(waits.waits == expected);
}
// [/snippet:stub-test]

// [snippet:mock-test]
// The requirement here is about the calls themselves: a rejected number
// gets exactly one message, ever. A mock states that directly.
// Set up: one expected call, answered "rejected". If the service retried within the run,
// or sent again on the second run, the mock would report an unexpected send.
LLD_TEST(a_rejected_number_is_tried_once_and_never_again) {
    MemoryBook book;
    book.book({1, "Chidi", "555-0102", eight_am + 2h});
    ManualClock clock(eight_am);
    MockNotifier notifier;
    // The expectation is stated before the service runs: exactly this call, once.
    notifier.expect_send("555-0102", "Hi Chidi, your appointment is today at 10:00.",
                         SendResult::rejected);
    ReminderService service(book, notifier, clock, no_wait);

    LLD_CHECK_EQ(service.run(), (RunReport{0, 1, 0}));  // the one expected call: rejected
    clock.advance(1h);
    LLD_CHECK_EQ(service.run(), (RunReport{0, 0, 0}));  // no call at all: the mock stays quiet
    notifier.verify();  // and the expected call did come
}
// [/snippet:mock-test]
