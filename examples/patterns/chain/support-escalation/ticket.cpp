#include "ticket.hpp"

std::string format_cents(int cents) {
    const int pennies = cents % 100;
    return "$" + std::to_string(cents / 100) + (pennies < 10 ? ".0" : ".") + std::to_string(pennies);
}

std::vector<Ticket> sample_tickets() {
    return {
        {1, Category::account, Severity::low, "password reset", 0},
        {2, Category::billing, Severity::low, "charged twice", 1999},
        {3, Category::technical, Severity::high, "export fails", 0},
        {4, Category::billing, Severity::high, "order cancelled", 12000},
        {5, Category::technical, Severity::critical, "site down", 0},
        {6, Category::legal, Severity::low, "copy of my data", 0},
    };
}
