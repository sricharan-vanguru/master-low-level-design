#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "hire.hpp"

// After steps 3 and 4: working out the statement is separate from
// writing it as text, and a quote reuses the pricing.
namespace v3 {

// [snippet:split]
// Throws std::invalid_argument if the hire is shorter than one day.
long long hire_cents(const Hire& hire);
long long deposit_cents(const Hire& hire);
std::string money(long long cents);  // 1234 -> "12.34"
std::string_view category_name(Category category);

// One line of a statement, already worked out: the words describing the
// hire and its charge in cents.
struct StatementLine {
    std::string description;  // "drill (power), 3 days"
    long long amount_cents;
};

// The whole statement as numbers, before any text is written. A plain
// struct with public members: it is a result to read, with no rule the
// code must protect after it is built.
struct Statement {
    std::string customer;              // the customer's name
    std::vector<StatementLine> lines;  // one per hire, in order
    long long hire_total_cents;        // sum of the lines' amounts
    long long deposit_total_cents;     // sum of the deposits
};

// Works out every line and total. Throws std::invalid_argument for a
// hire shorter than one day. Returns the Statement by value.
Statement build_statement(const Customer& customer);  // the numbers
// Writes a Statement as the text the shop prints. Only reads the
// Statement. It has no checks of its own, so it never refuses a Statement
// (building the strings can still fail if memory runs out).
std::string format_text(const Statement& statement);  // the words
// format_text(build_statement(customer)): same name, same output as v1.
std::string statement(const Customer& customer);      // both, as before
// [/snippet:split]

// [snippet:quote]
// What a hire would cost, before it starts. Uses the same rules as the
// statement because it calls the same functions. Returns one line of
// text, e.g. "drill (power), 7 days: 75.00 plus 50.00 refundable deposit".
// Throws std::invalid_argument for fewer than one day.
std::string quote(const Tool& tool, int days);
// [/snippet:quote]

}  // namespace v3
