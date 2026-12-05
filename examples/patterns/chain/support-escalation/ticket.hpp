#pragma once

#include <string>
#include <vector>

// [snippet:ticket]
// What a ticket is about, and how urgent it is. `enum class` keeps the
// names inside the type (Category::billing, Severity::critical) and stops
// them from being mixed up with plain ints.
enum class Category { account, billing, technical, legal };
enum class Severity { low, high, critical };

// One customer request: the data that every level looks at to decide
// whether to take it. A plain struct with a default for each field, so a
// ticket can be written as a brace list in field order, such as
// {2, Category::billing, Severity::low, "charged twice", 1999}.
struct Ticket {
    int id = 0;
    Category category = Category::account;
    Severity severity = Severity::low;
    std::string topic;
    // Money is a whole number of cents (1999 is $19.99), so there are no
    // rounding errors from floating-point numbers.
    int refund_cents = 0;  // 0: no refund asked for
};

// The answer the customer gets (FR-4): who dealt with the ticket, such as
// "billing agent" or "triage queue", and what they did, in plain words.
struct Resolution {
    std::string handled_by;
    std::string action;
};
// [/snippet:ticket]

std::string format_cents(int cents);  // 1999 -> "$19.99"
std::vector<Ticket> sample_tickets();
