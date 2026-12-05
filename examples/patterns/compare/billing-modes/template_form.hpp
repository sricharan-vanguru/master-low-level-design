#pragma once

#include <string_view>

#include "billing.hpp"

// The plan as the bill's class: a base class fixes the steps of every
// bill, and each derived class supplies only the plan's own charge.
namespace template_form {

using billing::Cents;

// [snippet:template]
// A month's bill, with the plan built into the class: a MeteredBill is
// always metered. The base class owns the steps every bill shares; a
// derived class fills in only the plan's charge and its name. Amounts are
// Cents, a whole number of cents (1'000 is 10.00; the ' only groups digits).
class MonthlyBill {
public:
    // Virtual, so a bill deleted through a MonthlyBill pointer is
    // destroyed properly. Copying is switched off (`= delete`), for every
    // plan too: a bill is used where it is, never copied.
    virtual ~MonthlyBill() = default;
    MonthlyBill(const MonthlyBill&) = delete;
    MonthlyBill& operator=(const MonthlyBill&) = delete;

    // The fixed steps: the plan's charge, then the cap, then tax.
    // Throws std::invalid_argument for negative usage.
    // Not virtual, so no plan can change the order or skip the cap or tax.
    Cents total(int gigabytes) const;
    // Public, non-virtual, and it just asks the private virtual plan_name.
    std::string_view plan() const { return plan_name(); }

protected:
    // Only derived classes can create a MonthlyBill.
    MonthlyBill() = default;

private:
    // Pure virtual (`= 0`): each plan must supply them. Private: a plan can
    // override them, but only MonthlyBill's own code can call them, so the
    // charge is never seen without the cap and tax.
    virtual Cents plan_charge(int gigabytes) const = 0;  // the one step that varies
    virtual std::string_view plan_name() const = 0;
};

// The three plans. `final`: no class derives from them. `override` asks
// the compiler to check that each really replaces a MonthlyBill function.
// Each returns a string literal as a std::string_view, which is safe: a
// literal lives for the whole program.
class FlatBill final : public MonthlyBill {
private:
    Cents plan_charge(int gigabytes) const override;  // 10.00, whatever the usage
    std::string_view plan_name() const override { return "flat"; }
};

class MeteredBill final : public MonthlyBill {
private:
    Cents plan_charge(int gigabytes) const override;  // 0.05 per GB
    std::string_view plan_name() const override { return "metered"; }
};

class TieredBill final : public MonthlyBill {
private:
    Cents plan_charge(int gigabytes) const override;  // first 50 GB free, then 0.08 per GB
    std::string_view plan_name() const override { return "tiered"; }
};
// [/snippet:template]

}  // namespace template_form
