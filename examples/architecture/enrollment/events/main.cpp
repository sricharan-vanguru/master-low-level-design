#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>

#include "billing.hpp"
#include "enrollment.hpp"
#include "notifier.hpp"
#include "queued_dispatcher.hpp"
#include "sync_dispatcher.hpp"
#include "wiring.hpp"

namespace {

domain::StudentId id(std::string_view text) { return *domain::StudentId::parse(text); }

domain::Course software_design() {  // one seat, so a second student waits
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", 1};
}

void attempt(const std::string& command, const std::function<std::string()>& run) {
    std::cout << "> " << command << ": ";
    try {
        std::cout << run() << '\n';
    } catch (const std::exception& error) {
        std::cout << "threw: " << error.what() << '\n';
    }
}

void print_results(const domain::Course& course, const billing::Billing& billing,
                   const notify::Notifier& notifier) {
    std::cout << "seated:";
    for (const domain::StudentId& student : course.seated()) std::cout << ' ' << student.text();
    std::cout << "; waiting: " << course.waitlist().size() << '\n';
    std::cout << "charged:";
    for (const billing::FeeCharged& charge : billing.charges()) {
        std::cout << ' ' << charge.student.text() << ' ' << charge.amount;
    }
    std::cout << "\nsent:\n";
    for (const std::string& mail : notifier.sent()) std::cout << "  " << mail << '\n';
}

// [snippet:run-sync]
// The composition root for the synchronous run. The locals are declared in
// the order they depend on each other: the components, then the
// subscriptions that refer to them, then the dispatcher that reads the
// subscriptions, then the use case that borrows the dispatcher. They are
// destroyed in reverse, so nothing outlives what it points to.
// attempt(label, run), defined above, prints the label and the reply, or
// "threw: " and the message if the call throws.
void run_sync() {
    std::cout << "== synchronous dispatch ==\n";
    billing::Billing billing{100};
    notify::Notifier notifier;
    notifier.add_address(id("S1"));  // S2's address is not known yet
    events::Subscribers subscribers;
    app::wire(subscribers, billing, notifier);
    events::SyncDispatcher dispatcher{subscribers};
    app::Enrollment enrollment{software_design(), dispatcher};  // CS101 with one seat

    // S1 is seated; billing and the notifier both run inside enroll.
    attempt("enroll S1", [&] { return enrollment.enroll(id("S1")); });
    // S2 is waitlisted, then telling S2 throws: the caller sees a failure,
    // but S2 stays on the waitlist.
    attempt("enroll S2", [&] { return enrollment.enroll(id("S2")); });
    // S2 is promoted and charged, then telling S2 about the charge throws
    // before the promotion notice is even tried.
    attempt("drop S1", [&] { return enrollment.drop(id("S1")); });
    print_results(enrollment.course(), billing, notifier);
}
// [/snippet:run-sync]

// [snippet:run-queued]
// The same components and wiring, with a QueuedDispatcher: the use cases
// only queue events, and handlers run when dispatcher.run() is called.
void run_queued() {
    std::cout << "== queued dispatch ==\n";
    billing::Billing billing{100};
    notify::Notifier notifier;
    notifier.add_address(id("S1"));
    events::Subscribers subscribers;
    app::wire(subscribers, billing, notifier);
    events::QueuedDispatcher dispatcher{subscribers};
    app::Enrollment enrollment{software_design(), dispatcher};

    attempt("enroll S1", [&] { return enrollment.enroll(id("S1")); });
    attempt("enroll S2", [&] { return enrollment.enroll(id("S2")); });
    std::cout << "pending: " << dispatcher.pending() << '\n';  // #1 and #2, not yet handled
    // Handles #1 and #2, and #3, the charge billing publishes while
    // handling #1. Telling S2 fails and is recorded, not thrown.
    dispatcher.run();
    attempt("drop S1", [&] { return enrollment.drop(id("S1")); });
    dispatcher.run();  // #4, the promotion, and #5, billing's charge for it
    print_results(enrollment.course(), billing, notifier);

    std::cout << "failures:\n";
    for (const auto& failure : dispatcher.failures()) {
        std::cout << "  #" << failure.number << ' ' << failure.handler << ": " << failure.reason
                  << '\n';
    }
    std::cout << "-- S2's address is added; the failures are retried --\n";
    notifier.add_address(id("S2"));
    // Each failed notifier call (for #2, #4, #5) is run once more, and now
    // succeeds. Billing is not called again, so nobody is charged twice.
    dispatcher.retry_failures(3);
    print_results(enrollment.course(), billing, notifier);
    std::cout << "failures left: " << dispatcher.failures().size() << "\ntrace:\n";
    for (const std::string& line : dispatcher.trace()) std::cout << "  " << line << '\n';
}
// [/snippet:run-queued]

}  // namespace

int main() {
    run_sync();
    run_queued();
}
