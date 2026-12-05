#pragma once

#include <string>
#include <vector>

#include "customers.hpp"
#include "logger.hpp"

// [snippet:import]
// One accepted line: whose order it is and what they are charged.
struct Order {
    std::string customer_id;
    int charged_cents = 0;  // after the customer's discount, rounded down

    bool operator==(const Order&) const = default;
};

// What an import produced: the orders it accepted, in input order, and
// how many lines it refused. The reasons for refusing go to the logger,
// not here.
struct ImportResult {
    std::vector<Order> orders;
    int skipped = 0;
};

// Each line is "customer,amount_cents", with an amount from 1 to
// 10000000 cents. A line that does not parse, or names an unknown
// customer, is skipped, and the reason is logged; a summary is logged
// at the end. Pass a NullLogger to discard the messages.
// `Logger& log` is a reference: it cannot be null, so the function never
// has to ask whether there is a logger. It borrows the logger only for
// the length of the call. Never throws for a bad line; bad lines are
// counted in `skipped`.
ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers, Logger& log);
// [/snippet:import]

namespace before {

// [snippet:before]
// Without a Null Object: the logger is optional, so every use checks it.
// `Logger*` is a pointer that may hold nullptr, meaning "no logger". The
// type alone does not say whether it is optional, borrowed, or owned;
// the comment on the parameter has to.
ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers,
                           Logger* log);  // may be null
// [/snippet:before]

}  // namespace before

namespace flawed {

// Uses find_or_unknown, so an unknown customer is not skipped.
ImportResult import_orders(const std::vector<std::string>& lines, const CustomerDirectory& customers, Logger& log);

}  // namespace flawed
