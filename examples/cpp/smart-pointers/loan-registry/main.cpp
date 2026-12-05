#include "registry.hpp"

#include <iostream>
#include <memory>

using lld::smart::FlatFee;
using lld::smart::GracePeriodFee;
using lld::smart::LoanRegistry;
using lld::smart::LoanRules;

int main() {
    std::cout << std::boolalpha;
    // [snippet:usage]
    // std::make_unique<FlatFee>(10) creates a FlatFee charging 10 per day on
    // the heap and returns the unique_ptr that owns it. It is a temporary, so
    // it can be handed straight to the registry, which takes ownership.
    // LoanRules{21, 2} fills max_days = 21 and max_renewals = 2, in order.
    LoanRegistry registry(std::make_unique<FlatFee>(10), LoanRules{21, 2});
    std::cout << "fee for 3 days late: " << registry.fee_for(3) << '\n';  // 3 * 10

    // The registry deletes the FlatFee and owns the new policy instead.
    registry.set_fee_policy(std::make_unique<GracePeriodFee>(2, 10));
    std::cout << "with a grace period: " << registry.fee_for(3) << '\n';  // (3 - 2) * 10

    // Loan 1 shares the 21-day rules with the registry: two owners.
    const int first = registry.open_loan("Middlemarch");
    // A weak_ptr watches the 21-day rules without owning them: it does not
    // keep them alive, it can only report whether they still exist. (The
    // shared_ptr returned by current_rules is a temporary, gone at the `;`.)
    std::weak_ptr<const LoanRules> old_rules = registry.current_rules();

    // The registry switches to new 14-day rules. Loan 1 is now the only
    // owner of the 21-day rules, so they stay alive.
    registry.update_rules(LoanRules{14, 1});
    const int second = registry.open_loan("Persuasion");  // shares the 14-day rules

    // find returns a pointer to the loan, and `->` reaches through it.
    std::cout << "first loan: " << registry.find(first)->rules().max_days << " days\n";
    std::cout << "second loan: " << registry.find(second)->rules().max_days << " days\n";
    // expired() is true once the watched object is gone. main set
    // std::boolalpha just before this snippet, so a bool prints as true or
    // false instead of 1 or 0.
    std::cout << "old rules still alive: " << !old_rules.expired() << '\n';

    // Erasing loan 1 destroys it and its shared_ptr; the count of the
    // 21-day rules drops to 0, so they are destroyed too.
    registry.close_loan(first);  // the last user of the old rules
    std::cout << "old rules still alive: " << !old_rules.expired() << '\n';
    // [/snippet:usage]
}
