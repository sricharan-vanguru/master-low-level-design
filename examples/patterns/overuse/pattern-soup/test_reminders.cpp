#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "before.hpp"
#include "lld_test.hpp"
#include "loans.hpp"
#include "reminders.hpp"

using namespace std::chrono;

namespace {
const Date today = year{2026} / November / 18;
const std::vector<Loan> loans{
    {"ana@example.com", "Dune", today + days{1}},
    {"li@example.com", "Emma", today + days{2}},
    {"sam@example.com", "Ulysses", today + days{1}},
};
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure, printing both values, unless actual == expected.
// They come from the site's small test header, lld_test.hpp. `loans` and
// `today` (18 November 2026) are shared by every test in this file: Dune
// and Ulysses are due on the 19th, Emma on the 20th.
// These three tests pass. Each one pins down behaviour of the
// pattern-heavy version that nobody asked for.

// Start-up code that runs twice (a reload, a second test) subscribes twice.
LLD_TEST(before_a_second_subscribe_sends_every_reminder_twice) {
    auto& service = before::ReminderService::instance();
    service.reset();  // the singleton outlives every test, so each must clear it first
    RecordingSender sender;
    auto context = std::make_shared<before::ReminderContext>(before::ReminderContext{today});
    before::MailListener listener{sender, context};
    service.configure(context, std::make_unique<before::DueTomorrow>(context));
    service.subscribe(listener);
    service.subscribe(listener);  // accepted: the same pointer is stored twice
    service.run(loans);
    LLD_CHECK_EQ(sender.sent.size(), std::size_t{4});  // two reminders, each sent twice
    service.reset();  // and clear it after, or the next test calls a destroyed listener
}

// The count lives in the shared context, so it is never "this run's" count.
LLD_TEST(before_the_count_includes_earlier_runs) {
    auto& service = before::ReminderService::instance();
    service.reset();
    RecordingSender sender;
    auto context = std::make_shared<before::ReminderContext>(before::ReminderContext{today});
    before::MailListener listener{sender, context};
    service.configure(context, std::make_unique<before::DueTomorrow>(context));
    service.subscribe(listener);
    LLD_CHECK_EQ(service.run(loans), 2);
    // The same loans and the same day, yet 4: the 2 from the first run plus
    // this run's 2, because the listener keeps adding to context->sent.
    LLD_CHECK_EQ(service.run(loans), 4);
    service.reset();
}

// Anyone holding the context can change what the strategy selects.
LLD_TEST(before_a_change_elsewhere_changes_the_selection) {
    auto context = std::make_shared<before::ReminderContext>(before::ReminderContext{today});
    // const, yet its answer changes: it reads the date through the pointer.
    const before::DueTomorrow strategy{context};
    LLD_CHECK_EQ(strategy.select(loans).size(), std::size_t{2});  // Dune, Ulysses
    context->today += days{1};  // say, a report that also holds the context
    // Today is now the 19th, so "tomorrow" is the 20th: only Emma.
    LLD_CHECK_EQ(strategy.select(loans).size(), std::size_t{1});
}
// [/snippet:before-tests]

// [snippet:tests]
// The simplified version's tests: no reset, no shared object, no set-up
// beyond the data. LLD_CHECK(condition) records a failure if the condition
// is false; it is used for the vector comparison, which LLD_CHECK_EQ
// could not print. LLD_TEST and LLD_CHECK_EQ are as above.

// The rule alone, with no sender at all, for three different days.
LLD_TEST(reminders_are_for_loans_due_tomorrow_only) {
    const std::vector<Reminder> reminders = reminders_due(loans, today);
    const std::vector<Reminder> expected{
        {"ana@example.com", "'Dune' is due back on 2026-11-19"},
        {"sam@example.com", "'Ulysses' is due back on 2026-11-19"},
    };
    LLD_CHECK(reminders == expected);
    LLD_CHECK(reminders_due(loans, today - days{1}).empty());  // nothing due on the 18th
    // From the 19th, tomorrow is the 20th.
    LLD_CHECK_EQ(reminders_due(loans, today + days{1}).size(), std::size_t{1});  // Emma
}

// Two calls each return 2, this call's count, while the one fake sender
// records all 4 reminders it was given.
LLD_TEST(each_send_counts_only_its_own_reminders) {
    RecordingSender sender;
    LLD_CHECK_EQ(send_reminders(loans, today, sender), 2);
    LLD_CHECK_EQ(send_reminders(loans, today, sender), 2);
    LLD_CHECK_EQ(sender.sent.size(), std::size_t{4});
}

// "Tomorrow" from 30 November must be 1 December, not 31 November.
// year{2026} / December / 1 is std::chrono's way of writing a date.
LLD_TEST(reminders_cross_a_month_end) {
    const Date last_day = year{2026} / November / 30;
    const std::vector<Loan> december{{"ana@example.com", "Dune", year{2026} / December / 1}};
    const std::vector<Reminder> reminders = reminders_due(december, last_day);
    LLD_CHECK_EQ(reminders.size(), std::size_t{1});
    LLD_CHECK_EQ(reminders.front().text, std::string{"'Dune' is due back on 2026-12-01"});
}
// [/snippet:tests]
