#include "strategy_form.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace strategy_form {

Cents Flat::charge(int /*gigabytes*/) const { return 1'000; }

Cents Metered::charge(int gigabytes) const { return Cents{5} * gigabytes; }

Cents Tiered::charge(int gigabytes) const {
    return gigabytes <= 50 ? 0 : Cents{8} * (gigabytes - 50);
}

Cents bill_total(const PricingRule& rule, int gigabytes) {
    billing::require_usage(gigabytes);
    const Cents net = std::min(rule.charge(gigabytes), billing::monthly_cap);
    return billing::with_tax(net);
}

namespace {
std::unique_ptr<PricingRule> require_rule(std::unique_ptr<PricingRule> rule) {
    if (!rule) {
        throw std::invalid_argument{"an account needs a pricing rule"};
    }
    return rule;
}
}  // namespace

Account::Account(std::unique_ptr<PricingRule> rule) : rule_{require_rule(std::move(rule))} {}

void Account::change_plan(std::unique_ptr<PricingRule> rule) {
    rule_ = require_rule(std::move(rule));
}

}  // namespace strategy_form
