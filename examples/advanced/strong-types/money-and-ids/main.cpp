// ADV-03 example: an invoice built from strong types.
#include "invoice.hpp"

#include <iostream>
#include <stdexcept>

// [snippet:main]
int main() {
    // `using pay::Money;` lets this function write Money for pay::Money.
    using pay::Currency;
    using pay::Money;
    using pay::Quantity;

    // Each argument says what it is: swapping the two ids would not compile.
    pay::Invoice invoice(pay::InvoiceId{7}, pay::CustomerId{42}, Currency::eur);
    // 3 notebooks at 499 cents (EUR 4.99) each, then one pen at EUR 1.25.
    invoice.add_line("Notebook", Quantity{3}, Money::from_minor(499, Currency::eur));
    invoice.add_line("Pen", Quantity{1}, Money::from_minor(125, Currency::eur));

    std::cout << "Invoice " << invoice.id().value() << " for customer "
              << invoice.customer().value() << '\n';
    // A range-for over the invoice's vector of lines; each Line is looked at
    // through a const reference, so nothing is copied or changed.
    for (const pay::Line& line : invoice.lines()) {
        std::cout << "  " << line.quantity.count() << " x " << line.description << " at "
                  << to_string(line.unit_price) << '\n';
    }
    // 1250 basis points is 12.5%. The ' in 1'250 is only a digit separator.
    const auto discount = pay::Discount::basis_points(1'250);
    const Money total = invoice.total(discount);
    std::cout << "Subtotal " << to_string(invoice.subtotal()) << ", " << to_string(discount)
              << " off, total " << to_string(total) << '\n';

    std::cout << "In 4 instalments:";
    // allocate returns a temporary vector; the range-for keeps it alive
    // until the loop ends. Each Money is small, so it is copied by value.
    for (const Money part : pay::allocate(total, 4)) {
        std::cout << ' ' << to_string(part);
    }
    std::cout << '\n';

    // Mistakes in data are caught when a value is made or combined.
    // A yen price: add_line's + finds the two currencies and throws
    // CurrencyMismatch, and the invoice is left unchanged.
    try {
        invoice.add_line("Tea", Quantity{2}, Money::from_minor(300, Currency::jpy));
    } catch (const pay::CurrencyMismatch& error) {
        std::cout << "Rejected: " << error.what() << '\n';
    }
    // Quantity{0} throws std::invalid_argument while the arguments are being
    // made, so add_line is never even called.
    try {
        invoice.add_line("Ink", Quantity{0}, Money::from_minor(899, Currency::eur));
    } catch (const std::invalid_argument& error) {
        std::cout << "Rejected: " << error.what() << '\n';
    }
    std::cout << "Still " << invoice.lines().size() << " lines, subtotal "
              << to_string(invoice.subtotal()) << '\n';
}
// [/snippet:main]
