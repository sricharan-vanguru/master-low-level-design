#pragma once

#include "invoice.hpp"
#include "tax_rates.hpp"

// [snippet:invoicing]
// Creates invoices: gives each the next number and the rate for the
// customer's country today. It does not store or print them.
class Invoicing {
public:
    // `rates` is not owned and must outlive this object.
    // Invoicing keeps a reference, not a copy, so a later rates.set(...)
    // is seen by the next create(): new invoices get the new rate.
    // `explicit` stops a TaxRates from turning into an Invoicing by
    // accident, for example when passed to a function.
    explicit Invoicing(const TaxRates& rates) : rates_(rates) {}
    // A temporary would be destroyed at once and leave rates_ dangling.
    // TaxRates&& matches a temporary, such as Invoicing{TaxRates{}}.
    // `= delete` makes that call a compile error instead of a dangling
    // reference found at run time.
    explicit Invoicing(TaxRates&&) = delete;

    // Throws std::out_of_range if the customer's country has no rate, and
    // then no number is used up (see invoice.cpp). Otherwise returns a new
    // Invoice by value: the caller owns it from then on.
    [[nodiscard]] Invoice create(const Customer& customer);

private:
    // A reference to someone else's TaxRates; const because Invoicing only
    // reads rates, never sets them.
    const TaxRates& rates_;
    int next_number_ = 1;  // the number the next successful create() gives
};
// [/snippet:invoicing]
