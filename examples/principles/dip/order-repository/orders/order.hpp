#pragma once

#include <string>
#include <string_view>
#include <vector>

// [snippet:order]
// Plain data in the orders module's own words. Nothing here knows how or
// where orders are stored.

// Where an order is in its life. A new order is placed; it then either
// ships or is cancelled.
enum class OrderStatus { placed, shipped, cancelled };

// One line of an order: which product (its SKU, a stock code such as
// "pen-blue"), how many, and the price of one, in whole cents so that no
// rounding of fractions can creep in. long long leaves room for big totals.
struct OrderLine {
    std::string sku;
    int quantity;
    long long unit_price_cents;

    // `= default` asks the compiler to write ==: two lines are equal when
    // every member is equal. The tests use it to compare whole orders.
    bool operator==(const OrderLine&) const = default;
};

// A whole order. The struct holds its lines by value, in a vector: copying
// an Order copies its lines too.
struct Order {
    int id;
    std::string customer;
    std::vector<OrderLine> lines;
    OrderStatus status;

    bool operator==(const Order&) const = default;
};

// The sum of quantity * unit price over all lines.
long long total_cents(const Order& order);
// "placed", "shipped", or "cancelled". A string_view is a read-only view
// of text; these views point at string literals, which last as long as
// the program does, so the view never dangles.
std::string_view status_name(OrderStatus status);
// [/snippet:order]
