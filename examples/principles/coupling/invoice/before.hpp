#pragma once

#include <map>
#include <string>
#include <vector>

#include "common.hpp"

// [snippet:before]
// Before: one service does numbering, storage, tax, and two output formats.
// This is the flawed design. Read it for where the tax rate comes from:
// a global table that any code can change, read again every time an
// invoice is totalled or printed.
namespace before {

// Every invoice reads this table whenever it computes tax.
// The table maps a country code to a VAT percent: "IE" -> 23, and so on.
// `inline` lets a header define a variable that every file sees as one
// shared object. It is not const, so any code anywhere can write
// before::vat_percent["IE"] = 21, and no function signature warns that
// totals and printouts depend on it. That is the bug this page is about.
inline std::map<std::string, int> vat_percent{{"DE", 19}, {"FR", 20}, {"IE", 23}};

// Numbers, stores, totals, and prints invoices, all in one class. An
// invoice is known to callers only by its number: they create one, then
// pass the number back to every other call. Each call that takes a number
// uses invoices_.at(number), which throws std::out_of_range for a number
// that was never created.
class InvoiceService {
public:
    // Starts a new, empty invoice for this customer and returns its number
    // (1, 2, 3, ...).
    int create(const Customer& customer);
    // Adds one line to invoice `number`. The Line is taken by value and
    // then moved into the invoice's list.
    void add_line(int number, Line line);
    // with_tax false: the subtotal; true: subtotal plus tax.
    // The bool is a switch the caller flips to pick a path inside the
    // function (control coupling). The tax uses today's rate from the
    // global table, not the rate when the invoice was issued. With
    // with_tax true, throws std::out_of_range if the customer's country is
    // not in the table.
    [[nodiscard]] int total_cents(int number, bool with_tax) const;
    // html false: plain text; true: an HTML table.
    // Another switch: one function holding two unrelated layouts.
    [[nodiscard]] std::string render(int number, bool html) const;

private:
    // What is kept for one invoice: who it is for, and its lines. Note what
    // is missing: the tax rate. It is looked up again each time instead.
    struct Draft {
        Customer customer;
        std::vector<Line> lines;
    };
    // Every invoice, found by its number. All four functions use this map,
    // which is why the class looks cohesive at first sight.
    std::map<int, Draft> invoices_;
    // The number the next create() hands out. Only create() uses it.
    int next_number_ = 1;
};

}  // namespace before
// [/snippet:before]
