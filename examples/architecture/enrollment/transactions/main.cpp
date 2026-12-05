#include <exception>
#include <iostream>
#include <string>

#include "enrollment_app.hpp"

namespace {

domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }
domain::CourseCode code(const char* text) { return *domain::CourseCode::parse(text); }

// Runs one use case and prints its reply, or the failure that stopped it.
template <typename UseCase>
void step(const char* label, UseCase use_case) {
    std::cout << "> " << label << '\n';
    try {
        std::cout << use_case() << '\n';
    } catch (const std::exception& failure) {
        std::cout << "failed: " << failure.what() << '\n';
    }
}

void print_accounts(const store::Store<billing::BillingTables>& billing) {
    for (const auto& [id, account] : billing.committed().accounts) {
        std::cout << id.text() << " owes " << account.owed() << '\n';
    }
}

}  // namespace

// [snippet:main]
// The composition root and a scripted run. step(label, use_case), defined
// above, prints the label, runs the lambda, and prints its reply, or
// "failed: " and the exception's message if it throws. Each lambda
// captures by reference ([&]) the registrar or relay it calls.
int main() {
    // Two separate stores, declared first so that they outlive the
    // registrar and the relay, which keep pointers to them. Locals are
    // destroyed in reverse order, so the stores go last.
    store::Store<app::EnrollmentTables> enrollment;
    store::Store<billing::BillingTables> billing;
    app::Registrar registrar{enrollment, 100};  // a fee of 100 per seat
    app::BillingRelay relay{enrollment, billing};

    // Set-up: five transactions, five commits. CS101 has a single seat.
    registrar.add_course(code("CS101"), "Software Design", 1);
    registrar.add_course(code("MA101"), "Linear Algebra", 30);
    for (const char* id : {"S1", "S2", "S3"}) registrar.add_student(student(id));

    // S1 takes the only seat and queues m1; S2 is waitlisted (no message).
    step("enroll S1 CS101", [&] { return registrar.enroll(student("S1"), code("CS101")); });
    step("enroll S2 CS101", [&] { return registrar.enroll(student("S2"), code("CS101")); });
    // The next commit to the enrollment store will throw store::Refused.
    // The seat in MA101, S3's load, and the m2 message were all made in the
    // transaction's copy, and all three are dropped with it.
    enrollment.fail_next_commit();
    step("enroll S3 MA101, and the commit fails",
         [&] { return registrar.enroll(student("S3"), code("MA101")); });
    step("enroll S3 CS101", [&] { return registrar.enroll(student("S3"), code("CS101")); });
    std::cout << registrar.report();

    // Frees S1's seat: S2 is promoted, and m2 for S2 is queued in the same
    // transaction as the promotion.
    step("drop S1 CS101", [&] { return registrar.drop(student("S1"), code("CS101")); });
    std::cout << registrar.report();

    // The relay charges m1 in billing (committed there), then fails to
    // remove m1 from the outbox: S1 owes 100 and m1 is still waiting.
    enrollment.fail_next_commit();
    step("deliver, and removing the first message fails",
         [&] { return std::to_string(relay.deliver()) + " delivered"; });
    print_accounts(billing);
    // m1 again (billing sees a repeat and charges nothing), then m2.
    step("deliver again", [&] { return std::to_string(relay.deliver()) + " delivered"; });
    print_accounts(billing);
    std::cout << registrar.report();

    std::cout << "enrollment store: " << enrollment.commits() << " commits, " << enrollment.rollbacks()
              << " rollbacks\n";
}
// [/snippet:main]
