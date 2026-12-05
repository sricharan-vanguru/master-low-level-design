#include "rate_rules.hpp"

#include <stdexcept>

void check_rates(const Rates& rates) {
    for (int rate : {rates.food_bp, rates.books_bp, rates.clothing_bp, rates.general_bp}) {
        if (rate < 0 || rate > 10000) {
            throw std::invalid_argument{"a rate must be between 0 and 10000 basis points"};
        }
    }
}

int rate_for(const Rates& rates, Category category) {
    switch (category) {
        case Category::food: return rates.food_bp;
        case Category::books: return rates.books_bp;
        case Category::clothing: return rates.clothing_bp;
        case Category::general: return rates.general_bp;
    }
    throw std::invalid_argument{"unknown category"};
}

RateRule::RateRule(Rates rates) : rates_{rates} { check_rates(rates_); }

// [snippet:rates-impl]
// One line: amount_cents(line) checks the line and gives price x quantity,
// rate_for picks this category's rate, and tax_at applies it with the
// shared rounding. Example (north): a 33.33 lamp at 2000 is 667 cents.
long long RateRule::tax_cents(const Line& line) const {
    return tax_at(amount_cents(line), rate_for(rates_, line.category));
}
// [/snippet:rates-impl]

ExemptBelowRule::ExemptBelowRule(Rates rates, Category category, long long exempt_below_cents)
    : rates_{rates}, category_{category}, exempt_below_cents_{exempt_below_cents} {
    check_rates(rates_);
    if (exempt_below_cents_ < 0) {
        throw std::invalid_argument{"the exemption threshold must not be negative"};
    }
}

// [snippet:exempt-impl]
long long ExemptBelowRule::tax_cents(const Line& line) const {
    // Computed before the exemption test on purpose: a line with a bad
    // quantity or price throws here, instead of slipping through as 0.
    const long long amount = amount_cents(line);  // validates the line first
    // The exemption needs both: the right category AND a unit price (the
    // price of one item, not the whole line) strictly below the threshold.
    // `<`, not `<=`: an item at exactly the threshold is taxed.
    if (line.category == category_ && line.unit_price_cents < exempt_below_cents_) {
        return 0;
    }
    // Not exempt: the same calculation as RateRule.
    return tax_at(amount, rate_for(rates_, line.category));
}
// [/snippet:exempt-impl]
