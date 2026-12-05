#include "registry.hpp"

#include <lld_test.hpp>

#include <memory>
#include <stdexcept>

using lld::smart::FlatFee;
using lld::smart::GracePeriodFee;
using lld::smart::LoanRegistry;
using lld::smart::LoanRules;

// [snippet:tests]
LLD_TEST(registry_requires_a_policy) {
    LLD_CHECK_THROWS(LoanRegistry(nullptr, LoanRules{}), std::invalid_argument);
}

LLD_TEST(replacing_the_policy_changes_fees) {
    LoanRegistry registry(std::make_unique<FlatFee>(10), LoanRules{});
    LLD_CHECK_EQ(registry.fee_for(2), 20);
    registry.set_fee_policy(std::make_unique<GracePeriodFee>(2, 10));
    LLD_CHECK_EQ(registry.fee_for(2), 0);
    LLD_CHECK_EQ(registry.fee_for(5), 30);
}

LLD_TEST(open_loans_keep_the_rules_they_were_opened_under) {
    LoanRegistry registry(std::make_unique<FlatFee>(10), LoanRules{21, 2});
    const int id = registry.open_loan("Middlemarch");
    registry.update_rules(LoanRules{14, 1});
    LLD_CHECK_EQ(registry.find(id)->rules().max_days, 21);
    LLD_CHECK_EQ(registry.current_rules()->max_days, 14);
}

LLD_TEST(old_rules_are_destroyed_with_their_last_loan) {
    LoanRegistry registry(std::make_unique<FlatFee>(10), LoanRules{21, 2});
    const int id = registry.open_loan("Middlemarch");
    const std::weak_ptr<const LoanRules> old_rules = registry.current_rules();
    registry.update_rules(LoanRules{14, 1});
    LLD_CHECK(!old_rules.expired());  // the open loan still shares them
    registry.close_loan(id);
    LLD_CHECK(old_rules.expired());   // nobody owns them any more
}
// [/snippet:tests]
