#include <iostream>
#include <string>
#include <vector>

#include "customers.hpp"
#include "import.hpp"
#include "logger.hpp"

int main() {
    CustomerDirectory customers;
    customers.add({"ana", "Ana", 10});
    customers.add({"raj", "Raj", 0});
    const std::vector<std::string> lines{"ana,2000", "bo,1500", "raj,12x", "raj,999", "ana"};

    // [snippet:usage]
    // The caller decides once which logger to use. This one writes each
    // message to the console after "  log: ". It borrows std::cout, which
    // lives for the whole program, so the borrow is safe.
    StreamLogger console{std::cout, "  log: "};
    // console is passed as a Logger&: import_orders sees only the interface.
    const ImportResult result = import_orders(lines, customers, console);

    // The same call with the Null Object: the import runs exactly as
    // before and every log call simply does nothing.
    NullLogger quiet;  // for a caller that does not want the reasons
    const ImportResult again = import_orders(lines, customers, quiet);
    // [/snippet:usage]
    std::cout << "quiet import: " << again.orders.size() << " imported, " << again.skipped << " skipped\n";
    std::cout << "same orders both times: " << (result.orders == again.orders ? "yes" : "no") << '\n';

    MemoryLogger kept;
    const ImportResult checked = before::import_orders(lines, customers, &kept);
    const ImportResult unlogged = before::import_orders(lines, customers, nullptr);
    std::cout << "the null-check version agrees: "
              << (checked.orders == result.orders && unlogged.orders == result.orders ? "yes" : "no") << " ("
              << kept.messages().size() << " messages kept)\n";

    MemoryLogger flawed_log;
    const ImportResult hidden = flawed::import_orders(lines, customers, flawed_log);
    std::cout << "with a null customer: " << hidden.orders.size() << " imported, " << hidden.skipped << " skipped\n";
    for (const Order& order : hidden.orders) {
        if (order.customer_id.empty()) {
            std::cout << "  an order for no customer, charged " << order.charged_cents << " cents\n";
        }
    }
}
