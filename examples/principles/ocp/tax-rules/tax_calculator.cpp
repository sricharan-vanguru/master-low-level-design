#include "tax_calculator.hpp"

#include <stdexcept>
#include <utility>

void TaxCalculator::add_region(std::string region, std::unique_ptr<const TaxRule> rule) {
    if (region.empty()) {
        throw std::invalid_argument{"a region needs a name"};
    }
    if (!rule) {
        throw std::invalid_argument{"a region needs a tax rule: " + region};
    }
    if (rules_.contains(region)) {
        throw std::invalid_argument{"region already added: " + region};
    }
    rules_.emplace(std::move(region), std::move(rule));
}

// [snippet:calculator-impl]
long long TaxCalculator::tax_cents(std::string_view region,
                                   const std::vector<Line>& basket) const {
    // find returns an iterator: a position in the map. If the name is not
    // there, it returns end(), the position "one past the last entry".
    const auto found = rules_.find(region);
    if (found == rules_.end()) {
        // std::string{region} makes a string from the string_view so it
        // can be joined to the message with +.
        throw std::out_of_range{"no tax rule for region: " + std::string{region}};
    }
    // found->second is the map entry's value, the unique_ptr; `*` gives
    // the rule it points to. A reference, not a copy: the map still owns
    // the rule, and `rule` is only a name for it during this call.
    const TaxRule& rule = *found->second;
    long long total = 0;
    for (const Line& line : basket) {
        // A virtual call: RateRule's or ExemptBelowRule's tax_cents runs,
        // whichever this region was given. This loop never changes when a
        // new kind of rule is added.
        total += rule.tax_cents(line);
    }
    return total;
}
// [/snippet:calculator-impl]
