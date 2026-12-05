#include "order.hpp"

long long total_cents(const Order& order) {
    long long total = 0;
    for (const OrderLine& line : order.lines) {
        total += line.quantity * line.unit_price_cents;
    }
    return total;
}

std::string_view status_name(OrderStatus status) {
    switch (status) {
        case OrderStatus::placed:
            return "placed";
        case OrderStatus::shipped:
            return "shipped";
        case OrderStatus::cancelled:
            return "cancelled";
    }
    return "unknown";
}
