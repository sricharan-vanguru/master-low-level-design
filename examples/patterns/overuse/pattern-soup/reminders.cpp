#include "reminders.hpp"

#include <chrono>
#include <vector>

// [snippet:after-impl]
std::vector<Reminder> reminders_due(const std::vector<Loan>& loans, Date today) {
    // Date is std::chrono::sys_days, a count of days, so adding one day
    // handles month and year ends: 2026-11-30 plus one day is 2026-12-01.
    const Date tomorrow = today + std::chrono::days{1};
    std::vector<Reminder> reminders;
    for (const Loan& loan : loans) {
        if (loan.due == tomorrow) {
            // The braces build a Reminder from its two fields, in order: the
            // address it goes to, and the text.
            reminders.push_back({loan.member_email,
                                 "'" + loan.title + "' is due back on " + to_text(loan.due)});
        }
    }
    return reminders;
}

// Decide first, with the pure function, then do the one thing that
// reaches outside the program: send.
int send_reminders(const std::vector<Loan>& loans, Date today, MailSender& sender) {
    const std::vector<Reminder> reminders = reminders_due(loans, today);
    for (const Reminder& reminder : reminders) {
        sender.send(reminder);
    }
    // size() is an unsigned std::size_t; static_cast<int> converts it to
    // the int this function returns, on purpose and visibly.
    return static_cast<int>(reminders.size());
}
// [/snippet:after-impl]
