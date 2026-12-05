#include "before.hpp"

namespace before {

int InvoiceService::create(const Customer& customer) {
    const int number = next_number_++;
    invoices_[number] = Draft{customer, {}};
    return number;
}

void InvoiceService::add_line(int number, Line line) {
    invoices_.at(number).lines.push_back(std::move(line));
}

// [snippet:before-impl]
// Adds up the lines and, if asked, the tax. The bool picks the path: with
// with_tax false the function returns early with the plain subtotal.
// Throws std::out_of_range for an unknown invoice number (invoices_.at),
// and, when with_tax is true, for a country missing from the global table.
int InvoiceService::total_cents(int number, bool with_tax) const {
    // A const reference to the stored draft: it reads the invoice in place,
    // without copying it, and promises not to change it.
    const Draft& draft = invoices_.at(number);
    int subtotal = 0;
    // Each line costs quantity times unit price, in cents.
    for (const Line& line : draft.lines) subtotal += line.quantity * line.unit_cents;
    if (!with_tax) return subtotal;
    // Where it goes wrong: the rate is read from the global table now, at
    // the moment of the call. If someone changed vat_percent since the
    // invoice was issued, this total changes too.
    return subtotal + tax_on(subtotal, vat_percent.at(draft.customer.country));
}

// Builds the printable invoice as one string, in one of two layouts chosen
// by `html`. Both layouts live in this one function, though they share
// nothing but the data.
std::string InvoiceService::render(int number, bool html) const {
    const Draft& draft = invoices_.at(number);
    const int percent = vat_percent.at(draft.customer.country);  // the global, again
    // Two calls to total_cents, one per value of the switch. Each looks up
    // the invoice again, and the `true` call reads today's rate again;
    // percent above was read the same way, so a printout reprinted after a
    // rate change shows the new rate.
    const int subtotal = total_cents(number, false);
    const int total = total_cents(number, true);
    // The text is built up piece by piece: += appends to the end of `out`.
    std::string out;
    if (html) {
        // HTML layout: a heading, one table row per line, then the total.
        out += "<h1>Invoice " + std::to_string(number) + "</h1>\n<table>\n";
        for (const Line& line : draft.lines) {
            out += "<tr><td>" + line.description + "</td><td>" +
                   euros(line.quantity * line.unit_cents) + "</td></tr>\n";
        }
        out += "</table>\n<p>Total: " + euros(total) + "</p>\n";
    } else {
        // Plain-text layout. std::to_string turns an int into its digits,
        // and euros turns cents into "14.95". The VAT amount is worked out
        // as total - subtotal, which is the same tax_on(...) value.
        out += "Invoice " + std::to_string(number) + " for " + draft.customer.name + '\n';
        for (const Line& line : draft.lines) {
            out += "  " + std::to_string(line.quantity) + " x " + line.description + " @ " +
                   euros(line.unit_cents) + " = " + euros(line.quantity * line.unit_cents) +
                   '\n';
        }
        out += "Subtotal: " + euros(subtotal) + '\n';
        out += "VAT " + std::to_string(percent) + "%: " + euros(total - subtotal) + '\n';
        out += "Total: " + euros(total) + '\n';
    }
    return out;
}
// [/snippet:before-impl]

}  // namespace before
