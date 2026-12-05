// A morning at the clinic: the reminder job runs, runs again, and runs
// two hours later. The production wiring is real except for the clock,
// which is fixed so that the output is the same on every run, and the
// vendor library, which is a console stand-in that prints each message.

#include "memory_book.hpp"
#include "reminders.hpp"
#include "sms_notifier.hpp"

#include <chrono>
#include <iostream>
#include <thread>

namespace {

using namespace std::chrono_literals;
using clinic::Minutes;

class DemoClock final : public clinic::Clock {
public:
    [[nodiscard]] Minutes now() const override { return time; }
    Minutes time = 8h;  // day 0, 08:00
};

void print(const char* when, const clinic::RunReport& r) {
    std::cout << when << ": sent " << r.sent << ", rejected " << r.rejected << ", failed "
              << r.failed << '\n';
}

}  // namespace

int main() {
    // [snippet:composition]
    // Every object is a local of main, created before the service, so all of them outlive
    // it (locals are destroyed in reverse order). The service holds references to them.
    clinic::MemoryBook book;  // fields: id, patient, phone, start (minutes from day 0)
    book.book({1, "Asha", "+15550100", 10h + 30min});      // day 0, 10:30
    book.book({2, "Ben", "+15550101", 24h + 7h + 45min});  // day 1, 07:45
    book.book({3, "Chidi", "555-0102", 11h});  // not a valid number
    book.book({4, "Dana", "+15550103", 24h + 9h});         // day 1, 09:00

    DemoClock clock;               // fixed at 08:00 on day 0 until main changes it
    clinic::SmsNotifier notifier;  // the real adapter; the demo links the console vendor
    // The real waiting function: a lambda with no captures that pauses this thread.
    const clinic::Sleeper sleep = [](std::chrono::milliseconds wait) {
        std::this_thread::sleep_for(wait);
    };
    // The service takes its own copy of `sleep` (the parameter is by value); the rest are
    // passed by reference.
    clinic::ReminderService service(book, notifier, clock, sleep);
    // [/snippet:composition]

    std::cout << "08:00 run\n";
    print("08:00", service.run());
    print("08:00 again", service.run());
    clock.time = 10h;
    std::cout << "10:00 run\n";
    print("10:00", service.run());
}
