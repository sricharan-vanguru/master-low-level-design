#include "registry.hpp"

#include <stdexcept>
#include <utility>

namespace lld::smart {

// [snippet:registry-impl]
// A unique_ptr cannot be copied, so std::move(policy) transfers ownership
// from the parameter to the member policy_ (the parameter is left null).
// std::make_shared<const LoanRules>(rules) creates one new LoanRules, a
// copy of `rules`, on the heap, owned by a shared_ptr whose count is 1.
// The null check is on policy_, which now holds what the caller passed. If
// it throws, the registry is never created and its members are cleaned up.
LoanRegistry::LoanRegistry(std::unique_ptr<FeePolicy> policy, LoanRules rules)
    : policy_(std::move(policy)),
      rules_(std::make_shared<const LoanRules>(rules)) {
    if (policy_ == nullptr) throw std::invalid_argument("a registry needs a fee policy");
}

// Checks first, so a null policy is refused and the old one is kept.
// Assigning a unique_ptr deletes the object it owned before.
void LoanRegistry::set_fee_policy(std::unique_ptr<FeePolicy> policy) {
    if (policy == nullptr) throw std::invalid_argument("a registry needs a fee policy");
    policy_ = std::move(policy);  // the previous policy is destroyed
}

// rules_ is pointed at a brand-new LoanRules. The registry gives up its
// share of the old rules; they are destroyed only if no open loan still
// shares them. The old object is never changed.
void LoanRegistry::update_rules(LoanRules rules) {
    rules_ = std::make_shared<const LoanRules>(rules);
}

// next_id_++ gives `id` the current value and then adds 1, so IDs run 1,
// 2, 3, ... Passing rules_ (not std::move(rules_)) copies the shared_ptr:
// the count goes up by one, and the registry keeps its own share.
// emplace adds the (id, loan) pair to the map; the temporary Loan is moved
// into the map's own storage.
int LoanRegistry::open_loan(std::string title) {
    const int id = next_id_++;
    loans_.emplace(id, Loan(std::move(title), rules_));  // the loan shares rules_
    return id;
}
// [/snippet:registry-impl]

bool LoanRegistry::close_loan(int id) { return loans_.erase(id) == 1; }

const Loan* LoanRegistry::find(int id) const {
    auto it = loans_.find(id);
    return it == loans_.end() ? nullptr : &it->second;
}

}  // namespace lld::smart
