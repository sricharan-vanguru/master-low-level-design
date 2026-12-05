// MOD-05 example: one order through its lifecycle.
//
// Ownership: main owns the order; the order owns its parts.
// Thread safety: single-threaded.
#include "order.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace lld::lifecycle;

namespace {

void print_cents(std::int64_t cents) {
    std::cout << '$' << cents / 100 << '.' << std::setw(2) << std::setfill('0') << cents % 100;
}

}  // namespace

int main() {
    // [snippet:usage]
    // A draft order for customer 7. Prices are in cents: 150 is $1.50.
    Order order{CustomerId{7}};
    order.add_line("PEN-01", 3, 150);
    order.add_line("PAD-A4", 1, 400);
    order.add_line("PEN-01", 2, 150);  // the same item again: one line, quantity 5
    order.apply_coupon({"SPRING10", 10});  // builds a Coupon: code, 10% off

    // print_cents (above main) prints cents as dollars, such as $1.50.
    for (const OrderLine& line : order.lines()) {
        std::cout << line.sku << " x" << line.quantity << " at ";
        print_cents(line.unit_price_cents);
        std::cout << '\n';
    }
    // coupon() returns the std::optional; `->code` reads the Coupon inside.
    // Safe here because a coupon was applied above.
    std::cout << "total with " << order.coupon()->code << ": ";
    print_cents(order.total_cents());
    std::cout << '\n';

    order.place();
    std::cout << "state: " << to_string(order.state()) << '\n';
    order.ship("TRK-123");  // `*order.tracking()` below: the string inside the optional
    std::cout << "state: " << to_string(order.state()) << ", tracking " << *order.tracking()
              << '\n';

    // A shipped order cannot be cancelled: cancel throws std::logic_error.
    // try/catch catches it here, and error.what() gives its message.
    try {
        order.cancel();
    } catch (const std::logic_error& error) {
        std::cout << "refused: " << error.what() << '\n';
    }
    // [/snippet:usage]
}
