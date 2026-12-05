#include "before.hpp"

#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace before {

namespace {

std::string key_for(int id) {
    return "order/" + std::to_string(id);
}

// The status is the second line of a row; returns where it starts and
// how long it is.
std::pair<std::size_t, std::size_t> status_field(const std::string& row) {
    const std::size_t start = row.find('\n') + 1;
    return {start, row.find('\n', start) - start};
}

void set_status(kv::Store& store, int id, std::string_view refused, std::string_view message,
                std::string_view new_status) {
    std::optional<std::string> row = store.get(key_for(id));
    if (!row) {
        throw std::out_of_range{"no order " + std::to_string(id)};
    }
    const auto [start, length] = status_field(*row);
    if (row->compare(start, length, refused) == 0) {
        throw std::logic_error{"order " + std::to_string(id) + std::string{message}};
    }
    row->replace(start, length, new_status);
    store.put(key_for(id), std::move(*row));
}

}  // namespace

OrderService::OrderService(kv::Store& store) : store_{store} {}

// [snippet:before-impl]
// Checks the order, picks the next id, writes the order as one text row,
// and returns the id. Business rules (a customer, at least one valid line)
// and storage details (the key "counter/order", the row layout) are
// mixed together in the same function.
int OrderService::place(std::string customer, std::vector<OrderLine> lines) {
    if (customer.empty()) {
        throw std::invalid_argument{"an order needs a customer"};
    }
    if (lines.empty()) {
        throw std::invalid_argument{"an order needs at least one line"};
    }
    // The next id lives under a key the rules have to know.
    // get returns an empty optional if the key is not stored yet: then this
    // is the first order and gets id 1. Otherwise std::stoi turns the
    // stored text, such as "4", into the int 4, and the new id is 5.
    const std::optional<std::string> last = store_.get("counter/order");
    const int id = last ? std::stoi(*last) + 1 : 1;

    // An ostringstream collects text in memory, like std::cout does on the
    // screen; row.str() below hands back what was written.
    std::ostringstream row;  // and so does the row format
    // Line 1 is the customer, line 2 the status. Nothing checks that the
    // customer has no newline, so a name can push a fake status onto line 2.
    row << customer << '\n' << "placed" << '\n';
    // One text line per order line: "pen-blue 3 120". The check of each
    // order line is buried inside the loop that writes the row.
    for (const OrderLine& line : lines) {
        if (line.sku.empty() || line.quantity < 1 || line.unit_price_cents < 1) {
            throw std::invalid_argument{"bad order line '" + line.sku + "'"};
        }
        row << line.sku << ' ' << line.quantity << ' ' << line.unit_price_cents << '\n';
    }
    // Written only after every line passed, so a refused order stores
    // nothing. key_for(id) builds the key "order/<id>", such as "order/1".
    store_.put("counter/order", std::to_string(id));
    store_.put(key_for(id), row.str());
    return id;
}

void OrderService::cancel(int id) {
    // Rule: a shipped order cannot be cancelled, checked on the raw text.
    // set_status (a helper above this snippet) reads the row, finds the
    // text between the first and second newline, throws
    // std::logic_error("order <id> has shipped") if that text is
    // "shipped", and otherwise replaces it with "cancelled" and writes the
    // row back. The rule only works if line 2 really is the status.
    set_status(store_, id, "shipped", " has shipped", "cancelled");
}
// [/snippet:before-impl]

void OrderService::ship(int id) {
    set_status(store_, id, "cancelled", " was cancelled", "shipped");
}

Order OrderService::get(int id) const {
    const std::optional<std::string> row = store_.get(key_for(id));
    if (!row) {
        throw std::out_of_range{"no order " + std::to_string(id)};
    }
    std::istringstream in{*row};
    Order order{id, {}, {}, OrderStatus::placed};
    std::string status;
    std::getline(in, order.customer);
    std::getline(in, status);
    if (status == "shipped") {
        order.status = OrderStatus::shipped;
    } else if (status == "cancelled") {
        order.status = OrderStatus::cancelled;
    }
    OrderLine line{};
    while (in >> line.sku >> line.quantity >> line.unit_price_cents) {
        order.lines.push_back(line);
    }
    return order;
}

}  // namespace before
