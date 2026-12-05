// Both designs issue the same invoice; then Ireland's VAT rate changes.
#include <iostream>

#include "before.hpp"
#include "format.hpp"
#include "invoicing.hpp"

int main() {
    // [snippet:usage]
    // One customer in Ireland and two lines: 2 x 12.50 and 1 x 40.00, so a
    // subtotal of 6500 cents. The braces fill the struct fields in order.
    const Customer ana{"Ana Byrne", "ana@example.com", "IE"};
    const Line pads{"Brake pads", 2, 1250};
    const Line labour{"Labour (1 hour)", 1, 4000};

    // The old design: the service keeps the invoice, and we keep its number.
    before::InvoiceService service;
    const int number = service.create(ana);
    service.add_line(number, pads);
    service.add_line(number, labour);

    // The new design: a rate table, a creator that reads it, and an Invoice
    // object that we hold ourselves. `rates` is declared first so that it
    // outlives `invoicing`, which keeps a reference to it. create() looks
    // up Ireland's 23% now and stores it in `first`.
    TaxRates rates;
    rates.set("DE", 19);
    rates.set("FR", 20);
    rates.set("IE", 23);
    Invoicing invoicing{rates};
    Invoice first = invoicing.create(ana);
    first.add_line(pads);
    first.add_line(labour);

    std::cout << "-- before: issued --\n" << service.render(number, false);
    std::cout << "-- after: issued --\n" << render_text(first);

    // Months later, the rate changes. Invoice 1 is printed again for the records.
    // The old design reads the global again and prints 21%; the new invoice
    // still holds 23%, because changing `rates` affects only invoices
    // created after this point.
    before::vat_percent["IE"] = 21;
    rates.set("IE", 21);

    std::cout << "-- before: printed again --\n" << service.render(number, false);
    std::cout << "-- after: printed again --\n" << render_text(first);
    // [/snippet:usage]
}
