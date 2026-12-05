#include "reminders.hpp"

#include <cstdio>
#include <utility>

namespace clinic {

namespace {
constexpr long long minutes_per_day = 24 * 60;
}

std::string reminder_text(const Appointment& appointment, Minutes now) {
    const long long start = appointment.start.count();
    const bool today = start / minutes_per_day == now.count() / minutes_per_day;
    char time[6];
    std::snprintf(time, sizeof time, "%02lld:%02lld", start % minutes_per_day / 60, start % 60);
    return "Hi " + appointment.patient + ", your appointment is " + (today ? "today" : "tomorrow") +
           " at " + time + ".";
}

ReminderService::ReminderService(const AppointmentBook& book, Notifier& notifier,
                                 const Clock& clock, Sleeper sleep, int attempts)
    : book_(book), notifier_(notifier), clock_(clock), sleep_(std::move(sleep)), attempts_(attempts) {}

// [snippet:run]
// One run of the reminder job. Asks the book for every appointment that starts in the next
// 24 hours, skips the ones already dealt with, sends each of the others a reminder (with
// retries), and counts what happened. Returns those counts; throws nothing of its own.
RunReport ReminderService::run() {
    using namespace std::chrono_literals;  // lets the code write 24h for "24 hours"
    const Minutes now = clock_.now();  // read the time once, so the whole run agrees on it
    RunReport report;                  // every count starts at 0
    // The window is [now, now + 24h): an appointment exactly 24 hours away is not due yet.
    // between() returns a new vector; the loop keeps it alive until the loop ends.
    for (const Appointment& a : book_.between(now, now + 24h)) {
        if (reminded_.contains(a.id)) continue;  // already sent or rejected: skip it
        // reminder_text builds the message as a temporary string. It lives until the switch
        // condition is finished, after deliver_with_retry returns, so the reference it holds
        // stays valid for every attempt. sleep_ is a named object: Sleep&& binds to it, no copy.
        switch (deliver_with_retry(notifier_, a.phone, reminder_text(a, now), attempts_, sleep_)) {
            case SendResult::sent:
                ++report.sent;
                reminded_.insert(a.id);  // done: later runs skip this appointment
                break;
            case SendResult::rejected:  // a bad number stays bad: do not try again
                ++report.rejected;
                reminded_.insert(a.id);
                break;
            case SendResult::unavailable:
                // Not remembered on purpose: the next run, if the appointment is still in
                // the window, tries again.
                ++report.failed;
                break;
        }
    }
    return report;
}
// [/snippet:run]

}  // namespace clinic
