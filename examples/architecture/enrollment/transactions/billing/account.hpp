#pragma once

#include <map>
#include <set>
#include <string>

#include "ids.hpp"

namespace billing {

// [snippet:account]
// An aggregate in another part of the system, with its own store. It
// remembers which charges it has taken, so a message delivered twice is
// charged once. It lives only inside BillingTables, so it is changed only
// through a transaction on billing's store.
class Account {
public:
    // A new account owes nothing and has taken no charges.
    explicit Account(domain::StudentId student) : student_{std::move(student)} {}

    const domain::StudentId& student() const { return student_; }
    int owed() const { return owed_; }

    // Adds the amount once per charge id. A repeated id changes nothing
    // and returns false. Remembering the id and adding the amount happen in
    // the same object, so they are committed together or not at all: a
    // receiver built this way is idempotent (doing it twice has the same
    // effect as doing it once).
    bool charge(const std::string& charge_id, int amount);

private:
    domain::StudentId student_;
    int owed_ = 0;
    std::set<std::string> taken_;  // charge ids already applied
};

// Everything billing's store holds: one account per student, created the
// first time that student is charged. Store<BillingTables> is a second,
// separate store; no transaction can span it and the enrollment store.
struct BillingTables {
    std::map<domain::StudentId, Account> accounts;
};
// [/snippet:account]

}  // namespace billing
