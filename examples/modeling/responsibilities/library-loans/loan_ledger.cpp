// MOD-01 example: loan ledger implementation.
//
// Ownership and thread safety: see loan_ledger.hpp.
#include "loan_ledger.hpp"

#include <algorithm>
#include <utility>

namespace lld::modeling {

bool LoanLedger::open(Loan loan) {
    std::string key = loan.copy_id;
    return by_copy_.try_emplace(std::move(key), std::move(loan)).second;
}

std::optional<Loan> LoanLedger::close(const std::string& copy_id) {
    const auto found = by_copy_.find(copy_id);
    if (found == by_copy_.end()) return std::nullopt;
    Loan closed = std::move(found->second);
    by_copy_.erase(found);
    return closed;
}

int LoanLedger::count_for(const std::string& member_id) const {
    return static_cast<int>(std::count_if(by_copy_.begin(), by_copy_.end(), [&](const auto& entry) {
        return entry.second.member_id == member_id;
    }));
}

}  // namespace lld::modeling
