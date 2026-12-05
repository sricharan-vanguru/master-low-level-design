#pragma once

#include <memory>
#include <string_view>

#include "billing.hpp"

// The plan as an object the account holds: the customer chooses it, and
// may change it at any time; the next bill uses the new plan.
namespace strategy_form {

using billing::Cents;

// [snippet:strategy]
// The strategy: one plan's formula, as an object of its own. The account
// holds one and can be handed another. Unlike MonthlyBill, it knows only
// the plan's charge; the cap and tax are in bill_total, below.
class PricingRule {
public:
    virtual ~PricingRule() = default;
    // Public this time: bill_total calls it, and a test can call it alone.
    virtual Cents charge(int gigabytes) const = 0;  // before the cap and tax
    virtual std::string_view name() const = 0;

protected:
    // Protected: only derived rules can be built or copied, and copying
    // through a PricingRule& (which would copy only the base part) does not
    // compile. A Flat can still be copied as a Flat.
    PricingRule() = default;
    PricingRule(const PricingRule&) = default;
    PricingRule& operator=(const PricingRule&) = default;
};

class Flat final : public PricingRule {
public:
    Cents charge(int gigabytes) const override;  // 10.00, whatever the usage
    std::string_view name() const override { return "flat"; }
};

class Metered final : public PricingRule {
public:
    Cents charge(int gigabytes) const override;  // 0.05 per GB
    std::string_view name() const override { return "metered"; }
};

class Tiered final : public PricingRule {
public:
    Cents charge(int gigabytes) const override;  // first 50 GB free, then 0.08 per GB
    std::string_view name() const override { return "tiered"; }
};

// The fixed steps, as a plain function: the rule's charge, then the cap,
// then tax. Throws std::invalid_argument for negative usage.
// Same steps and same results as MonthlyBill::total. The rule is borrowed
// through a const reference: not copied, not owned, not changed.
Cents bill_total(const PricingRule& rule, int gigabytes);
// [/snippet:strategy]

// [snippet:strategy-account]
// The context: an account that owns its pricing rule. The rule arrives as
// a std::unique_ptr, so the account becomes its only owner, and the rule
// is destroyed with the account or when it is replaced.
class Account final {
public:
    // Throws std::invalid_argument for a null rule.
    // A caller passes ownership in, as in
    // Account{std::make_unique<Metered>()}.
    explicit Account(std::unique_ptr<PricingRule> rule);

    // The customer's choice. Throws std::invalid_argument for a null rule.
    // The new rule replaces the old one, which is destroyed. If the new
    // one is null, the old rule stays in place.
    void change_plan(std::unique_ptr<PricingRule> rule);

    // *rule_ is the rule object itself. Whatever rule is held now is used,
    // so a plan change takes effect from the next bill.
    Cents close_month(int gigabytes) const { return bill_total(*rule_, gigabytes); }
    std::string_view plan() const { return rule_->name(); }

private:
    std::unique_ptr<PricingRule> rule_;  // never null, unless moved from
};
// [/snippet:strategy-account]

}  // namespace strategy_form
