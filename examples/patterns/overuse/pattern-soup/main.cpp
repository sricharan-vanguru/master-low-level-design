#include <chrono>
#include <iostream>
#include <memory>
#include <vector>

#include "before.hpp"
#include "loans.hpp"
#include "reminders.hpp"

int main() {
    using namespace std::chrono;
    const Date today = year{2026} / November / 18;
    const std::vector<Loan> loans{
        {"ana@example.com", "Dune", today + days{1}},
        {"li@example.com", "Emma", today + days{2}},
        {"sam@example.com", "Ulysses", today + days{1}},
    };

    // [snippet:before-usage]
    // Six objects or calls to set up, and a clean-up at the end, all for one
    // job. The context starts with today's date and sent = 0, and is shared:
    // main, the listener, the strategy, and the service each end up holding
    // a copy of the pointer.
    auto context = std::make_shared<before::ReminderContext>(before::ReminderContext{today});
    PrintingSender printer{std::cout};  // prints each reminder to the console
    before::MailListener listener{printer, context};
    // `auto&` binds a reference to the one service; `auto` alone would try
    // to copy it, and copying is deleted.
    auto& service = before::ReminderService::instance();
    service.configure(context, std::make_unique<before::DueTomorrow>(context));
    service.subscribe(listener);  // the service now holds &listener
    const int sent_before = service.run(loans);
    std::cout << "before: sent " << sent_before << '\n';
    service.reset();  // the service keeps &listener, a local; forget it before it dies
    // [/snippet:before-usage]

    // [snippet:usage]
    // The same job, simplified: one object to make, one call, and nothing
    // to clean up. The date and the sender are plain arguments.
    PrintingSender sender{std::cout};
    const int sent = send_reminders(loans, today, sender);
    std::cout << "after: sent " << sent << '\n';
    // [/snippet:usage]
}
