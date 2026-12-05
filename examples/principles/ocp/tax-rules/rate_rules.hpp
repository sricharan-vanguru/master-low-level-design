#pragma once

#include "line.hpp"
#include "tax_rule.hpp"

// [snippet:rates]
// One rate per category, in basis points (2000 = 20 %). Regions whose
// rules differ only in *numbers* need only a new Rates value.
struct Rates {
    int food_bp;
    int books_bp;
    int clothing_bp;
    int general_bp;
};

// Throws std::invalid_argument unless every rate is in 0..10000
// (0 % to 100 %).
void check_rates(const Rates& rates);
// Picks the one field of `rates` that belongs to `category`, e.g.
// rates.books_bp for Category::books. Shared by every rule, so the
// mapping from category to rate is written only once.
int rate_for(const Rates& rates, Category category);

// The common case: tax is the category's rate times the line amount.
// `final`: nothing derives from it. Extension goes through TaxRule.
class RateRule final : public TaxRule {
public:
    // Keeps a copy of `rates` and checks it, so a RateRule with a bad
    // rate never exists: throws std::invalid_argument for a rate outside
    // 0..10000.
    explicit RateRule(Rates rates);
    // Throws std::invalid_argument (from amount_cents) for a bad line.
    long long tax_cents(const Line& line) const override;

private:
    Rates rates_;  // a copy, owned by value; never changed after the check
};
// [/snippet:rates]

// [snippet:exempt]
// A different calculation, so a new class: lines of one category whose
// unit price is below a threshold pay no tax; all other lines use the
// rates as RateRule does.
// Example from main.cpp: category clothing, threshold 10000 cents
// (100.00), so a 15.00 t-shirt pays nothing and a 120.00 coat pays 8 %.
class ExemptBelowRule final : public TaxRule {
public:
    // Throws std::invalid_argument for a rate outside 0..10000 or a
    // negative threshold.
    ExemptBelowRule(Rates rates, Category category, long long exempt_below_cents);
    // Throws std::invalid_argument (from amount_cents) for a bad line,
    // even one that would have been exempt.
    long long tax_cents(const Line& line) const override;

private:
    Rates rates_;                   // the rates for every line not exempt
    Category category_;             // the one category that can be exempt
    long long exempt_below_cents_;  // unit prices strictly below this are exempt
};
// [/snippet:exempt]
