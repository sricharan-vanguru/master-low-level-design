#pragma once

// Appointment reminders for a dental clinic. The service decides who is
// reminded and when; where appointments come from, how a message is
// sent, what time it is, and how to wait are all seams that a test can
// replace.

#include <chrono>
#include <concepts>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace clinic {

// Minutes since the clinic's calendar began; day d starts at d * 1440.
using Minutes = std::chrono::minutes;

struct Appointment {
    int id = 0;
    std::string patient;
    std::string phone;
    Minutes start{};
};

// [snippet:ports]
// Port 1: where appointments come from. The service asks only one question: which
// appointments start in a time window? A database, a file, or a test's in-memory list can
// all answer it. Each port here is an interface: a class whose functions, apart from the
// destructor, are all `virtual ... = 0` (pure virtual), so it cannot be created
// directly; a concrete class derives from it and fills the functions in.
class AppointmentBook {
public:
    // A virtual destructor, so that deleting a concrete book through an AppointmentBook
    // pointer runs the concrete class's destructor too. `= default`: nothing extra to do.
    virtual ~AppointmentBook() = default;
    // Returns copies of the appointments with from <= start < to (the window includes
    // `from` and excludes `to`), in the order they were booked. `const`: asking does not
    // change the book.
    [[nodiscard]] virtual std::vector<Appointment> between(Minutes from, Minutes to) const = 0;
};

// What happened when one message was sent. This is the service's own vocabulary: it says
// nothing about any SMS vendor's status codes, which an adapter translates into these three.
enum class SendResult {
    sent,
    rejected,     // the number is not valid; trying again will not help
    unavailable,  // the network is busy; trying again later may
};

// Port 2: how a message is sent. Not `const`, because sending is an action (and a test
// double may record it). The two strings are passed by const reference: read, not copied.
class Notifier {
public:
    virtual ~Notifier() = default;
    [[nodiscard]] virtual SendResult send(const std::string& phone, const std::string& text) = 0;
};

// Port 3: what time it is, in minutes since the calendar began. Reading the time through an
// interface, instead of asking the system clock directly, is what lets a test fix the time.
class Clock {
public:
    virtual ~Clock() = default;
    [[nodiscard]] virtual Minutes now() const = 0;
};
// [/snippet:ports]

// The text of a reminder, such as "Hi Asha, your appointment is today at
// 10:30." "today" or "tomorrow" is judged from now.
[[nodiscard]] std::string reminder_text(const Appointment& appointment, Minutes now);

// [snippet:retry]
// Sends once, and if the network is busy, waits and tries again, up to
// `attempts` times in all, doubling the wait each time from 100 ms. A
// rejected number is never retried. `sleep` is called with each wait;
// it is a template parameter, so a test can pass a lambda that records
// the waits instead of sleeping, with no virtual call and no allocation.
// Returns the result of the last send: sent or rejected as soon as one comes, or unavailable
// if every attempt was busy. It always sends at least once, even if `attempts` is 0 or less.
//
// `template <class Sleep>`: Sleep stands for whatever type the caller's waiting function has
// (a lambda, a plain function, a std::function); the compiler writes one version of this
// function for each such type. The `requires` line is a constraint (a C++20 concept): this
// function exists only for a Sleep that can be called with a duration in milliseconds,
// so passing something else gives a clear compile error here. `Sleep&& sleep` accepts both
// a named function object and a temporary one without copying it. Inside, `sleep` is used
// as a named object (an lvalue), which is why the constraint checks `Sleep&`.
template <class Sleep>
    requires std::invocable<Sleep&, std::chrono::milliseconds>
[[nodiscard]] SendResult deliver_with_retry(Notifier& notifier, const std::string& phone,
                                            const std::string& text, int attempts, Sleep&& sleep) {
    std::chrono::milliseconds wait{100};  // the first wait; doubled after each one
    // No condition between the two semicolons: the loop runs until a `return` leaves it.
    for (int attempt = 1;; ++attempt) {
        const SendResult result = notifier.send(phone, text);
        // Stop if the answer is final (sent or rejected: retrying cannot change it), or if
        // this was the last attempt allowed. Either way, hand back this attempt's result.
        if (result != SendResult::unavailable || attempt >= attempts) return result;
        sleep(wait);  // busy, and attempts remain: wait, then go round again
        wait *= 2;    // 100 ms, then 200 ms, then 400 ms, ...
    }
}
// [/snippet:retry]

// [snippet:service]
// What one run did: how many reminders were sent, rejected, or failed. A plain value.
struct RunReport {
    int sent = 0;
    int rejected = 0;
    int failed = 0;  // still unavailable after every attempt; tried on the next run

    // `= default` asks the compiler to write ==, comparing the members one by one. That
    // lets a test write LLD_CHECK_EQ(service.run(), (RunReport{3, 0, 0})).
    friend bool operator==(const RunReport&, const RunReport&) = default;
};

// A Sleeper is any function that takes a duration and returns nothing: "wait this long".
// std::function can hold a lambda, a plain function, or any other callable of that shape,
// so the service does not need to be a template to accept different ones.
using Sleeper = std::function<void(std::chrono::milliseconds)>;

// Reminds each patient once, at the first run within 24 hours of the
// appointment. The book, notifier, and clock must outlive the service.
// It stores references to them, not copies: it owns none of them, which is what lets a test
// keep its own double and look at it after the service has used it. The Sleeper is the one
// thing it owns (a copy, taken by value). `attempts` is the most sends each reminder gets
// in one run, 3 unless the caller says otherwise (a default argument).
class ReminderService {
public:
    ReminderService(const AppointmentBook& book, Notifier& notifier, const Clock& clock,
                    Sleeper sleep, int attempts = 3);

    // One pass of the reminder job: sends what is due now and reports what happened.
    // Not const: it remembers who has been reminded, for the next run.
    RunReport run();

private:
    const AppointmentBook& book_;
    Notifier& notifier_;
    const Clock& clock_;
    Sleeper sleep_;
    int attempts_;
    std::set<int> reminded_;  // appointment IDs sent to, or rejected
};
// [/snippet:service]

}  // namespace clinic
