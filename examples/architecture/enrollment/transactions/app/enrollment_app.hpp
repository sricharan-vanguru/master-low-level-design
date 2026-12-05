#pragma once

#include <string>

#include "account.hpp"
#include "store.hpp"
#include "tables.hpp"

namespace app {

// [snippet:registrar]
// The use cases. Each one is one transaction, begun and committed here
// and nowhere else: the domain objects do not know there is a store, and
// the caller only hears the result, or an exception if the commit failed.
class Registrar {
public:
    // Keeps a pointer to the store, which must outlive the registrar (in
    // main, both are locals and the store is declared first).
    Registrar(store::Store<EnrollmentTables>& store, int fee) : store_{&store}, fee_{fee} {}

    // Set-up use cases: each adds one row in its own transaction, and
    // does nothing if the code or id is already there.
    void add_course(const domain::CourseCode& code, const std::string& title, int capacity);
    void add_student(const domain::StudentId& student);

    // Each returns a short reply such as "seated", "waitlisted",
    // "no_such_course" or "left_seat". A refusal is a reply, and commits
    // nothing. A failed commit is an exception (store::Refused, or
    // store::Conflict after three attempts), and keeps nothing.
    std::string enroll(const domain::StudentId& student, const domain::CourseCode& course);
    std::string drop(const domain::StudentId& student, const domain::CourseCode& course);

    std::string report() const;  // reads the committed tables

private:
    store::Store<EnrollmentTables>* store_;  // non-owning
    int fee_;  // charged for each seat
};
// [/snippet:registrar]

// [snippet:relay]
// Moves committed charge messages from the enrollment store to billing.
// The two stores share no transaction, so each message takes two:
// charge the account in billing's store, then remove the message from
// the outbox. If the second fails, the message stays and is delivered
// again; the account ignores a charge id it has already taken.
class BillingRelay {
public:
    // Both stores must outlive the relay; it owns neither.
    BillingRelay(store::Store<EnrollmentTables>& enrollment,
                 store::Store<billing::BillingTables>& billing)
        : enrollment_{&enrollment}, billing_{&billing} {}

    // Handles every waiting message, oldest first; returns how many.
    // If a commit in either store fails, the exception stops the loop and
    // reaches the caller; the message that failed, and every later one,
    // stay in the outbox for the next call.
    int deliver();

private:
    store::Store<EnrollmentTables>* enrollment_;      // non-owning
    store::Store<billing::BillingTables>* billing_;  // non-owning
};
// [/snippet:relay]

}  // namespace app
