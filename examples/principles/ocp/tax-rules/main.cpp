#include <iostream>
#include <memory>
#include <vector>

#include "before.hpp"
#include "line.hpp"
#include "rate_rules.hpp"
#include "tax_calculator.hpp"

int main() {
    const std::vector<Line> basket{
        {"bread", Category::food, 250, 2},
        {"novel", Category::books, 1200, 1},
        {"t-shirt", Category::clothing, 1500, 2},
        {"coat", Category::clothing, 12000, 1},
        {"lamp", Category::general, 3333, 1},
    };

    std::cout << "before:\n";
    for (before::Region region : {before::Region::north, before::Region::south}) {
        std::cout << "  " << before::region_name(region) << ' '
                  << before::tax_cents(basket, region) << '\n';
    }

    // [snippet:wiring]
    // The composition root: the one place that names concrete rules.
    // std::make_unique<RateRule>(...) creates a RateRule on the heap and
    // returns the std::unique_ptr that owns it; add_region takes that
    // ownership. (A unique_ptr<RateRule> converts to the parameter type,
    // unique_ptr<const TaxRule>, because a RateRule is a TaxRule.)
    // `Rates{.food_bp = 0, ...}` uses designated initializers (C++20): each
    // field is set by name, in the order the struct declares them.
    TaxCalculator calculator;
    calculator.add_region("north", std::make_unique<RateRule>(Rates{
        .food_bp = 0, .books_bp = 0, .clothing_bp = 2000, .general_bp = 2000}));
    calculator.add_region("south", std::make_unique<RateRule>(Rates{
        .food_bp = 500, .books_bp = 500, .clothing_bp = 1000, .general_bp = 1000}));

    // Added later. No existing class was edited for either region.
    calculator.add_region("east", std::make_unique<ExemptBelowRule>(
        Rates{.food_bp = 0, .books_bp = 0, .clothing_bp = 800, .general_bp = 800},
        Category::clothing, 10000));  // clothing under 100.00 an item: no tax
    calculator.add_region("west", std::make_unique<RateRule>(Rates{
        .food_bp = 0, .books_bp = 700, .clothing_bp = 700, .general_bp = 700}));
    // [/snippet:wiring]

    std::cout << "after:\n";
    for (const char* region : {"north", "south", "east", "west"}) {
        std::cout << "  " << region << ' ' << calculator.tax_cents(region, basket) << '\n';
    }
}
