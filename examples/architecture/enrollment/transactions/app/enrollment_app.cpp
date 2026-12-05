#include "enrollment_app.hpp"

#include <sstream>
#include <variant>

#include "in_transaction.hpp"
#include "registrar.hpp"

namespace app {

namespace {

template <typename... Handlers>
struct Overloaded : Handlers... {
    using Handlers::operator()...;
};
template <typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;

// Turns the course's events into charge messages in the same tables, so
// they are committed, or dropped, with the change itself. Every event
// type needs a handler, so a new one cannot be charged by accident.
// `tables` is the transaction's copy, never the committed tables.
void queue_charges(EnrollmentTables& tables, domain::Course& course, int fee) {
    // A small helper that adds one message to the back of the outbox. The
    // id is "m" followed by the counter; `next_message++` uses the current
    // number and then adds one, so the ids run m1, m2, m3, ...
    const auto charge = [&](const domain::StudentId& student, const domain::CourseCode& code) {
        tables.outbox.push_back(
            ChargeMessage{"m" + std::to_string(tables.next_message++), student, code, fee});
    };
    // take_events hands over the course's events and empties its list, so
    // an event is never charged twice. The vector it returns lives until
    // the end of the loop.
    for (const domain::CourseEvent& event : course.take_events()) {
        std::visit(Overloaded{
                       [&](const domain::StudentSeated& fact) { charge(fact.student, fact.course); },
                       [&](const domain::StudentPromoted& fact) { charge(fact.student, fact.course); },
                       [](const domain::StudentWaitlisted&) {},  // charged when promoted
                   },
                   event);
    }
}

const char* name(domain::EnrollStatus status) {
    switch (status) {
        case domain::EnrollStatus::seated: return "seated";
        case domain::EnrollStatus::waitlisted: return "waitlisted";
        case domain::EnrollStatus::already_in_course: return "already_in_course";
        case domain::EnrollStatus::at_course_limit: break;
    }
    return "at_course_limit";
}

template <typename Ids>
std::string list(const Ids& ids) {
    std::string out;
    for (const auto& id : ids) out += (out.empty() ? "" : " ") + id.text();
    return out.empty() ? "none" : out;
}

}  // namespace

void Registrar::add_course(const domain::CourseCode& code, const std::string& title, int capacity) {
    in_transaction(*store_, [&](EnrollmentTables& tables) {
        const bool added = tables.courses.try_emplace(code, code, title, capacity).second;
        return Result{added ? "added" : "exists", added};
    });
}

void Registrar::add_student(const domain::StudentId& student) {
    in_transaction(*store_, [&](EnrollmentTables& tables) {
        const bool added = tables.loads.try_emplace(student, student).second;
        return Result{added ? "added" : "exists", added};
    });
}

// [snippet:enroll]
// The enroll use case. All of its work is the lambda passed to
// in_transaction, which runs it on the transaction's copy of the tables
// and commits if it says it changed something. `[&]` lets the lambda use
// `student`, `code` and this registrar's fee_ by reference; they all
// outlive the call. The reply is the `.reply` of the Result that
// in_transaction returns. If the commit fails, no reply is returned: the
// exception goes to the caller instead.
std::string Registrar::enroll(const domain::StudentId& student, const domain::CourseCode& code) {
    return in_transaction(*store_, [&](EnrollmentTables& tables) {
               // Look both aggregates up in the copy. find returns an
               // iterator: end() means "not there", and otherwise
               // course->second is the Course itself (->first is the key).
               const auto course = tables.courses.find(code);
               if (course == tables.courses.end()) return Result{"no_such_course", false};
               const auto load = tables.loads.find(student);
               if (load == tables.loads.end()) return Result{"no_such_student", false};

               // Three changes, one transaction: the course, the load, and
               // the charge message. A refusal commits nothing, even if a
               // step had already changed the copy.
               // The domain service changes the copied load and course in
               // place (they are references into the copy, not into the
               // store), and says what happened.
               const domain::EnrollDecision decision = domain::enroll(load->second, course->second);
               // Seated and waitlisted change both aggregates; the two
               // refusals, already_in_course and at_course_limit, change
               // neither, so there is nothing to commit.
               const bool changed = decision.status == domain::EnrollStatus::seated ||
                                    decision.status == domain::EnrollStatus::waitlisted;
               // Turn the course's recorded events into outbox messages in
               // the same copy: a seat adds one ChargeMessage, and a
               // waitlist place adds none, but its event is still taken
               // out of the course.
               if (changed) queue_charges(tables, course->second, fee_);
               return Result{name(decision.status), changed};
           })
        .reply;
}
// [/snippet:enroll]

std::string Registrar::drop(const domain::StudentId& student, const domain::CourseCode& code) {
    return in_transaction(*store_, [&](EnrollmentTables& tables) {
               const auto course = tables.courses.find(code);
               const auto load = tables.loads.find(student);
               if (course == tables.courses.end() || load == tables.loads.end()) {
                   return Result{"not_in_course", false};
               }
               const domain::LeaveResult left = domain::drop(load->second, course->second);
               if (left == domain::LeaveResult::not_in_course) return Result{"not_in_course", false};
               queue_charges(tables, course->second, fee_);  // the promoted student, if any
               const bool seat = left == domain::LeaveResult::left_seat;
               return Result{seat ? "left_seat" : "left_waitlist", true};
           })
        .reply;
}

std::string Registrar::report() const {
    const EnrollmentTables& tables = store_->committed();
    std::ostringstream out;
    for (const auto& [code, course] : tables.courses) {
        out << code.text() << ": seated " << list(course.seated()) << "; waiting "
            << list(course.waitlist()) << '\n';
    }
    for (const auto& [student, load] : tables.loads) {
        out << student.text() << " takes " << list(load.courses()) << '\n';
    }
    out << "outbox:";
    if (tables.outbox.empty()) out << " empty";
    for (const ChargeMessage& message : tables.outbox) {
        out << ' ' << message.id << " (" << message.student.text() << ' '
            << message.course.text() << ')';
    }
    return out.str() + '\n';
}

// [snippet:deliver]
// One message at a time, oldest first, each in two transactions: charge in
// billing's store, then remove from the enrollment outbox. The loop runs
// until the committed outbox is empty. If either in_transaction call
// throws (a Refused commit, or a Conflict on the last attempt), the
// exception leaves deliver at once: everything committed before it stays
// committed, and the message being handled is still in the outbox.
int BillingRelay::deliver() {
    int delivered = 0;  // messages handled, including repeats billing ignored
    while (!enrollment_->committed().outbox.empty()) {
        // A copy of the oldest committed message, not a reference: each
        // commit to the enrollment store replaces its tables, and a
        // reference into the old outbox would then point at destroyed data
        // (for example, if the removal's work were rerun after a conflict).
        const ChargeMessage message = enrollment_->committed().outbox.front();

        // Transaction 1, in billing's store: one aggregate, the account.
        // The return value of in_transaction is not needed here.
        in_transaction(*billing_, [&](billing::BillingTables& tables) {
            // try_emplace finds the student's account, or makes a new one
            // (Account{message.student}) in the copy if there is none.
            // It returns a pair; .first is an iterator to the entry.
            auto account = tables.accounts.try_emplace(message.student, message.student).first;
            // charge returns false for an id the account has already taken.
            // Then changed is false, nothing is committed, and the owed
            // amount stays as it was: this is what makes a repeat harmless.
            const bool charged = account->second.charge(message.id, message.amount);
            return Result{charged ? "charged" : "already_charged", charged};
        });
        // If billing's commit threw (store::Refused), we never get here:
        // billing's copy was dropped, so no account and no charge was kept,
        // and the message is still in the outbox for the next call.

        // Transaction 2, in the enrollment store: the message is done.
        in_transaction(*enrollment_, [&](EnrollmentTables& tables) {
            // Remove it only if it is still at the front of this
            // transaction's copy. If it is gone (something else removed
            // it), nothing changes and nothing is committed.
            const bool first = !tables.outbox.empty() && tables.outbox.front().id == message.id;
            if (first) tables.outbox.pop_front();
            return Result{"removed", first};
        });
        // If this commit threw, the charge above is kept in billing but the
        // message stays in the outbox. The next deliver sends it again, and
        // the account's repeat check keeps the student from paying twice.
        ++delivered;
    }
    return delivered;
}
// [/snippet:deliver]

}  // namespace app
