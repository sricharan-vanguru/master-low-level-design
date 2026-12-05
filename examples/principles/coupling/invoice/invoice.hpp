#pragma once

#include <span>
#include <string>
#include <vector>

#include "common.hpp"

// [snippet:invoice]
// One invoice. The tax rate is fixed when the invoice is created, so an
// issued invoice never changes when the rates do.
// It does not know about TaxRates, numbering, or printing: it holds its own
// number, who it is billed to, its rate, and its lines, and it can total
// them. Everything it needs to answer is stored inside it.
class Invoice {
public:
    // Throws std::invalid_argument unless number > 0 and 0 <= tax_percent <= 100.
    // bill_to is taken by value and then moved into the member, so the
    // string is copied at most once, when the caller passes it in.
    Invoice(int number, std::string bill_to, int tax_percent);

    // Throws std::invalid_argument unless quantity > 0 and unit_cents >= 0.
    // A refused line is not added: the invoice is unchanged.
    void add_line(Line line);

    [[nodiscard]] int number() const noexcept { return number_; }
    [[nodiscard]] const std::string& bill_to() const noexcept { return bill_to_; }
    [[nodiscard]] int tax_percent() const noexcept { return tax_percent_; }
    // A read-only view of the lines, without copying them. std::span is a
    // pointer plus a length; <const Line> means callers can read the lines
    // but not change them. The view points into lines_, so it is valid only
    // until the next add_line (which may move the vector's storage) or
    // until the invoice is destroyed.
    [[nodiscard]] std::span<const Line> lines() const noexcept { return lines_; }

    // The three amounts, all in cents and all worked out on request from
    // the lines and the stored tax_percent_, never from a global table.
    // tax_on rounds to the nearest cent (halves round up).
    [[nodiscard]] int subtotal_cents() const;
    [[nodiscard]] int tax_cents() const { return tax_on(subtotal_cents(), tax_percent_); }
    [[nodiscard]] int total_cents() const { return subtotal_cents() + tax_cents(); }

private:
    int number_;
    std::string bill_to_;
    int tax_percent_;  // copied in at creation; nothing changes it later
    std::vector<Line> lines_;
};
// [/snippet:invoice]
