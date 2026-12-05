// MOD-01 example: the ledger knows which copies are out, with whom, and
// until when.
//
// Ownership: LoanLedger owns its Loan values. Thread safety: none.
#pragma once

#include <map>
#include <optional>
#include <string>

namespace lld::modeling {

// [snippet:ledger]
// One open loan: which copy, which member has it, and the day it is due
// back. A plain value: the ledger stores it, and close() hands it back.
struct Loan {
    std::string copy_id;
    std::string member_id;
    int due_day;  // day number; the example counts days from an arbitrary start
};

// Knows: every open loan, by copy ID.
// Does: opens and closes loans; counts a member's loans.
class LoanLedger {
public:
    // Returns false, changing nothing, if loan.copy_id is already on loan.
    // The Loan is taken by value and moved into the map.
    bool open(Loan loan);
    // Returns the closed loan, or nothing if the copy was not on loan.
    // std::optional<Loan> either holds a Loan or is empty (std::nullopt);
    // the loan is removed from the ledger and handed back to the caller.
    std::optional<Loan> close(const std::string& copy_id);

    // How many open loans this member has. It looks at every open loan, so
    // it takes time proportional to the number of loans (O(n)).
    [[nodiscard]] int count_for(const std::string& member_id) const;

private:
    // Open loans looked up by copy ID. One key per copy is what makes "a
    // copy can be on loan only once" true: a second open() for the same
    // copy finds the key taken. std::less<> works as in Catalog.
    std::map<std::string, Loan, std::less<>> by_copy_;
};
// [/snippet:ledger]

}  // namespace lld::modeling
