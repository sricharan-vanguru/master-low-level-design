#include "template_form.hpp"

#include <algorithm>

namespace template_form {

// [snippet:template-impl]
// The template method: the same three steps for every plan. For a metered
// bill at 120 GB: the charge is 600 cents, under the 5'000 cap, and 20%
// tax makes 720, printed as 7.20.
Cents MonthlyBill::total(int gigabytes) const {
    // Refuse negative usage first (throws std::invalid_argument), so no
    // plan's charge ever sees it.
    billing::require_usage(gigabytes);
    // plan_charge is a virtual call: it runs this bill's plan. std::min
    // keeps the smaller of the charge and the cap, so no bill goes over it.
    const Cents net = std::min(plan_charge(gigabytes), billing::monthly_cap);
    // Adds 20% tax and rounds to the nearest cent.
    return billing::with_tax(net);
}
// [/snippet:template-impl]

Cents FlatBill::plan_charge(int /*gigabytes*/) const { return 1'000; }

Cents MeteredBill::plan_charge(int gigabytes) const { return Cents{5} * gigabytes; }

Cents TieredBill::plan_charge(int gigabytes) const {
    return gigabytes <= 50 ? 0 : Cents{8} * (gigabytes - 50);
}

}  // namespace template_form
