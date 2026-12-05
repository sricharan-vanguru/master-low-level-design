#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "line.hpp"
#include "tax_rule.hpp"

// [snippet:calculator]
// Totals a basket's tax for a region. Closed against new regions: adding
// one is a call to add_region, made where the program is put together.
// The calculator never names a concrete rule; it only knows TaxRule.
class TaxCalculator {
public:
    // Registers `rule` under the name `region`, and takes ownership of it.
    // std::unique_ptr is a pointer that owns what it points to and deletes
    // it when it goes away; there is only ever one owner, so the caller
    // must hand it over (a temporary from std::make_unique, or std::move).
    // `const TaxRule`: once added, the rule can only be read.
    // Throws std::invalid_argument for an empty name, a null rule, or a
    // region that is already registered; the calculator is then unchanged.
    void add_region(std::string region, std::unique_ptr<const TaxRule> rule);

    // The total tax in cents on every line of `basket`, using the rule
    // registered for `region`. Throws std::out_of_range for a region that
    // was never added, so "no rule" never quietly means "no tax". Throws
    // std::invalid_argument for a bad line.
    long long tax_cents(std::string_view region, const std::vector<Line>& basket) const;

private:
    // Region name -> the rule the calculator owns for it. std::map keeps
    // the names sorted and finds one in O(log n). The third argument,
    // std::less<>, lets find() compare a std::string_view with the stored
    // std::string keys directly, without first building a std::string.
    std::map<std::string, std::unique_ptr<const TaxRule>, std::less<>> rules_;
};
// [/snippet:calculator]
