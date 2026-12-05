#pragma once

#include <vector>

#include "loans.hpp"

// [snippet:after]
// The reminders to send today: one for each loan due tomorrow.
// A pure function: it reads only its arguments and changes nothing, so the
// same loans and date always give the same reminders. `today` is a
// parameter, so a test can pass any date.
std::vector<Reminder> reminders_due(const std::vector<Loan>& loans, Date today);

// Sends today's reminders and returns how many were sent.
// Borrows loans and sender for the length of the call and keeps neither.
// The count is a return value, so it is this call's count and nothing
// else's.
int send_reminders(const std::vector<Loan>& loans, Date today, MailSender& sender);
// [/snippet:after]
