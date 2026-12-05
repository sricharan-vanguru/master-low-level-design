#include "kv_order_repository.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

constexpr std::string_view counter_key = "counter/order";

std::string key_for(int id) {
    return "order/" + std::to_string(id);
}

std::runtime_error corrupt(int id) {
    return std::runtime_error{key_for(id) + ": cannot read the stored row"};
}

OrderStatus parse_status(std::string_view text, int id) {
    for (const OrderStatus status :
         {OrderStatus::placed, OrderStatus::shipped, OrderStatus::cancelled}) {
        if (status_name(status) == text) {
            return status;
        }
    }
    throw corrupt(id);
}

bool storable_sku(const std::string& sku) {
    return !sku.empty() && std::none_of(sku.begin(), sku.end(), [](unsigned char letter) {
        return std::isspace(letter) != 0;
    });
}

}  // namespace

KvOrderRepository::KvOrderRepository(kv::Store& store) : store_{store} {}

int KvOrderRepository::next_id() {
    const std::optional<std::string> stored = store_.get(counter_key);
    int last = 0;
    if (stored) {
        try {
            last = std::stoi(*stored);
        } catch (const std::exception&) {
            throw std::runtime_error{std::string{counter_key} + ": cannot read the stored counter"};
        }
    }
    if (last == std::numeric_limits<int>::max()) {
        throw std::runtime_error{std::string{counter_key} + ": no ids left"};
    }
    const int next = last + 1;
    store_.put(std::string{counter_key}, std::to_string(next));
    return next;
}

// [snippet:adapter-impl]
// One row per order, one field per line:
//   customer
//   status
//   sku quantity unit_price_cents   (once for each order line)
// For example, order 2 is stored under the key "order/2" as the text
// "Lee\ncancelled\nlamp-desk 1 2999\n".
//
// save refuses (std::invalid_argument) what the row cannot hold, before
// writing anything: a newline in the customer would start a new line, and
// a space in a SKU would split it into two fields.
void KvOrderRepository::save(const Order& order) {
    // find returns std::string::npos ("no position") when there is no '\n'.
    if (order.customer.find('\n') != std::string::npos) {
        throw std::invalid_argument{"a customer name cannot contain a newline"};
    }
    std::ostringstream row;
    row << order.customer << '\n' << status_name(order.status) << '\n';
    for (const OrderLine& line : order.lines) {
        // storable_sku (a helper above this snippet): true if the SKU is not
        // empty and has no whitespace, such as a space, tab, or newline.
        if (!storable_sku(line.sku)) {
            throw std::invalid_argument{"SKU '" + line.sku + "' cannot be stored"};
        }
        row << line.sku << ' ' << line.quantity << ' ' << line.unit_price_cents << '\n';
    }
    // put replaces any row already stored under this key, which is what
    // the interface promises: saving again replaces the stored order.
    store_.put(key_for(order.id), row.str());
}

// The reverse of save: read the row and rebuild the Order, line by line.
// No row means no order (an empty optional). A row that does not match
// the format is not "no order" but damage, so it throws
// std::runtime_error: corrupt(id) (a helper above) builds that exception
// with the message "order/<id>: cannot read the stored row".
std::optional<Order> KvOrderRepository::find(int id) const {
    const std::optional<std::string> row = store_.get(key_for(id));
    if (!row) {
        return std::nullopt;
    }
    // An istringstream reads from a string the way std::cin reads from the
    // keyboard. *row is the text inside the optional.
    std::istringstream in{*row};
    // Start with the id, an empty customer, no lines, and a status that is
    // overwritten below.
    Order order{id, {}, {}, OrderStatus::placed};
    std::string status;
    // std::getline reads up to the next '\n' (and drops it). It reports
    // failure when there is nothing left to read, so a row with fewer than
    // two lines is corrupt.
    if (!std::getline(in, order.customer) || !std::getline(in, status)) {
        throw corrupt(id);
    }
    // parse_status (above): "shipped" becomes OrderStatus::shipped, and an
    // unknown word throws corrupt(id).
    order.status = parse_status(status, id);
    std::string text;
    // Every remaining line is one order line. The loop stops when getline
    // finds nothing more to read.
    while (std::getline(in, text)) {
        // Split one line, such as "pen-blue 3 120", at the spaces: >> reads
        // a word into sku, then a number into each of the other two.
        std::istringstream fields{text};
        OrderLine line{};
        // A stream converts to false once a read fails (a missing field,
        // or a word where a number should be), so this catches a bad line.
        if (!(fields >> line.sku >> line.quantity >> line.unit_price_cents)) {
            throw corrupt(id);
        }
        order.lines.push_back(std::move(line));  // move: line is not used again
    }
    return order;  // wrapped in an optional automatically: "found"
}
// [/snippet:adapter-impl]
