// The same items priced by the old code and the new rules.
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

#include "before.hpp"
#include "pricing.hpp"

int main() {
    // [snippet:usage]
    // Three items, each written as {name, price in cents, category}.
    const std::vector<Item> items{
        {"novel", 1999, Category::book},
        {"atlas", 4500, Category::book},
        {"coffee", 350, Category::cafe},
    };

    // std::setw(5) pads the next value to 5 characters, so the columns
    // line up: " 3.15" under "18.00".
    std::cout << "-- before: member price at the till and on the receipt --\n";
    for (const Item& item : items) {
        std::cout << "  till " << std::setw(5) << euros(before::till_member_price(item.price_cents))
                  << "  receipt " << before::receipt_member_line(item) << '\n';
    }

    std::cout << "-- after: one rule, asked by both --\n";
    for (const Item& item : items) {
        std::cout << "  till " << std::setw(5) << euros(till_price(item, Customer::member))
                  << "  receipt " << receipt_line(item, Customer::member) << '\n';
    }

    // A small fixed table: each entry pairs a label to print with the
    // Customer value it stands for. `const auto& [label, customer]` then
    // unpacks each pair into two names (a structured binding).
    std::cout << "-- after: every customer --\n";
    const std::pair<const char*, Customer> customers[]{{"regular", Customer::regular},
                                                       {"member", Customer::member},
                                                       {"student", Customer::student},
                                                       {"staff", Customer::staff}};
    for (const auto& [label, customer] : customers) {
        // std::left pads the label on the right (left-aligned); std::right
        // switches back, so the prices that follow are right-aligned.
        std::cout << "  " << std::left << std::setw(8) << label << std::right;
        for (const Item& item : items) std::cout << ' ' << std::setw(6) << euros(price_for(item, customer));
        std::cout << '\n';
    }
    // [/snippet:usage]
}
