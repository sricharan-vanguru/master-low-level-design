#pragma once

#include <cstdint>
#include <string>

// What every form of the billing code shares: amounts in whole cents,
// and the rules that apply to every bill, whatever the plan.
namespace billing {

using Cents = std::int64_t;

// [snippet:rules]
inline constexpr Cents monthly_cap = 5'000;  // no plan charges more than 50.00 before tax
inline constexpr int tax_percent = 20;
inline constexpr Cents late_fee = 500;  // added, untaxed, while a payment is overdue

// Adds tax and rounds to the nearest cent. Throws
// std::invalid_argument for a negative amount. Callers apply
// monthly_cap first, so net is small and cannot overflow.
Cents with_tax(Cents net);
// [/snippet:rules]

// "12.00". Throws std::invalid_argument for a negative amount.
std::string money(Cents amount);

// Throws std::invalid_argument for negative usage.
void require_usage(int gigabytes);

}  // namespace billing
