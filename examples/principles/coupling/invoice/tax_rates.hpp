#pragma once

#include <map>
#include <string>

// [snippet:tax-rates]
// Knows the current VAT rate for each country. Nothing else reads the table.
// It replaces the old global: the table is now private, so the only ways
// in are these two functions, and code that needs a rate must be handed a
// TaxRates object, which makes the dependency visible.
class TaxRates {
public:
    // Throws std::invalid_argument unless 0 <= percent <= 100.
    // Adds the country, or replaces its rate if it already has one. A
    // refused percent leaves the table unchanged.
    void set(const std::string& country, int percent);
    // Throws std::out_of_range for a country with no rate.
    // (It uses std::map::at, which throws instead of quietly adding a 0.)
    [[nodiscard]] int percent_for(const std::string& country) const;

private:
    // Country code -> percent, such as "IE" -> 23.
    std::map<std::string, int> percent_by_country_;
};
// [/snippet:tax-rates]
