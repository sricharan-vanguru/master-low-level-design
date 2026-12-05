#include <stdexcept>

#include "format.hpp"
#include "invoice.hpp"
#include "invoicing.hpp"
#include "tax_rates.hpp"

void TaxRates::set(const std::string& country, int percent) {
    if (percent < 0 || percent > 100) throw std::invalid_argument("percent must be 0 to 100");
    percent_by_country_[country] = percent;
}

int TaxRates::percent_for(const std::string& country) const {
    return percent_by_country_.at(country);
}

Invoice::Invoice(int number, std::string bill_to, int tax_percent)
    : number_(number), bill_to_(std::move(bill_to)), tax_percent_(tax_percent) {
    if (number <= 0) throw std::invalid_argument("invoice numbers start at 1");
    if (tax_percent < 0 || tax_percent > 100) throw std::invalid_argument("bad tax percent");
}

void Invoice::add_line(Line line) {
    if (line.quantity <= 0 || line.unit_cents < 0) throw std::invalid_argument("bad line");
    lines_.push_back(std::move(line));
}

int Invoice::subtotal_cents() const {
    int subtotal = 0;
    for (const Line& line : lines_) subtotal += line.quantity * line.unit_cents;
    return subtotal;
}

// [snippet:create]
// The only place that reads today's rate. It looks the rate up first and
// only then takes a number, so the order of the two lines matters.
Invoice Invoicing::create(const Customer& customer) {
    const int percent = rates_.percent_for(customer.country);  // may throw: nothing changed yet
    // next_number_++ hands out the current value and then adds one to it:
    // the first invoice gets 1 and next_number_ becomes 2. The rate goes
    // into the Invoice as a plain int, so later rate changes cannot reach it.
    return Invoice{next_number_++, customer.name, percent};
}
// [/snippet:create]

// [snippet:render-text]
std::string render_text(const Invoice& invoice) {
    std::string out = "Invoice " + std::to_string(invoice.number()) + " for " +
                      invoice.bill_to() + '\n';
    for (const Line& line : invoice.lines()) {
        out += "  " + std::to_string(line.quantity) + " x " + line.description + " @ " +
               euros(line.unit_cents) + " = " + euros(line.quantity * line.unit_cents) + '\n';
    }
    out += "Subtotal: " + euros(invoice.subtotal_cents()) + '\n';
    out += "VAT " + std::to_string(invoice.tax_percent()) + "%: " + euros(invoice.tax_cents()) +
           '\n';
    out += "Total: " + euros(invoice.total_cents()) + '\n';
    return out;
}
// [/snippet:render-text]
