#include "order.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace lld::lifecycle {

std::string_view to_string(OrderState state) noexcept {
    switch (state) {
        case OrderState::draft: return "draft";
        case OrderState::placed: return "placed";
        case OrderState::shipped: return "shipped";
        case OrderState::cancelled: return "cancelled";
    }
    return "unknown";
}

void Order::require(OrderState expected, std::string_view action) const {
    if (state_ != expected) {
        throw std::logic_error("cannot " + std::string(action) + " an order that is " +
                               std::string(to_string(state_)));
    }
}

std::int64_t Order::total_cents() const {
    std::int64_t total = 0;
    for (const OrderLine& line : lines_) {
        total += line.total_cents();
    }
    if (coupon_) {
        total -= total * coupon_->percent_off / 100;  // the discount rounds down
    }
    return total;
}

// [snippet:lines-impl]
// Adds `quantity` of an item. Both checks come before any change, so a
// refused call leaves the order as it was. Then there are two cases: the
// item is already in the order (add to that line), or it is new (create a
// line). Merging means each sku appears on at most one line.
void Order::add_line(std::string sku, int quantity, std::int64_t unit_price_cents) {
    require(OrderState::draft, "change");  // throws unless the order is a draft
    if (quantity <= 0 || unit_price_cents < 0) {
        throw std::invalid_argument("Order::add_line: bad quantity or price");
    }
    // std::find_if walks the lines from the first and stops at the first one
    // the lambda says yes to: here, the line with the same sku. [&] lets the
    // lambda read `sku` without copying it. The result is an iterator, a
    // position in the vector; lines_.end() (one past the last line) means
    // "not found".
    const auto same = std::find_if(lines_.begin(), lines_.end(),
                                   [&](const OrderLine& line) { return line.sku == sku; });
    if (same != lines_.end()) {
        // `same->` reaches the line the iterator points at. The new price is
        // not used: the line keeps the price it already had.
        same->quantity += quantity;
        return;
    }
    // A new item. {...} builds an OrderLine in field order; the sku string is
    // moved in, not copied, because add_line took its own copy by value.
    lines_.push_back({std::move(sku), quantity, unit_price_cents});  // the order creates its lines
}

// Removes the line for this sku, if there is one. std::erase_if (C++20)
// removes every element the lambda says yes to and returns how many it
// removed; because of the merging in add_line, that is 0 or 1. `> 0` turns
// the count into "was anything removed?". Removing the last line is allowed:
// a draft may be empty, and place() is what refuses an empty order.
bool Order::remove_line(std::string_view sku) {
    require(OrderState::draft, "change");
    return std::erase_if(lines_, [&](const OrderLine& line) { return line.sku == sku; }) > 0;
}
// [/snippet:lines-impl]

void Order::apply_coupon(Coupon coupon) {
    require(OrderState::draft, "change");
    if (coupon.percent_off < 1 || coupon.percent_off > 100) {
        throw std::invalid_argument("Order::apply_coupon: percent_off must be 1 to 100");
    }
    coupon_ = std::move(coupon);
}

// [snippet:transitions]
// Each transition checks first and changes last, so a refused call throws
// and leaves the order exactly as it was.

// draft -> placed. This is the one place the "at least one line" rule is
// checked: after it, no function can change the lines, so it stays true.
void Order::place() {
    require(OrderState::draft, "place");
    if (lines_.empty()) {
        throw std::logic_error("cannot place an order with no lines");
    }
    state_ = OrderState::placed;
}

// placed -> shipped. The tracking number and the state change together,
// which keeps "tracking present exactly when shipped" true. The string is
// moved into the std::optional, which then holds a value.
void Order::ship(std::string tracking) {
    require(OrderState::placed, "ship");
    tracking_ = std::move(tracking);
    state_ = OrderState::shipped;
}

// draft or placed -> cancelled. Two states are allowed, so require() (which
// takes one) does not fit, and the check is written out: refuse unless the
// state is draft or placed. Cancelling a cancelled order is refused too.
void Order::cancel() {
    if (state_ != OrderState::draft && state_ != OrderState::placed) {
        throw std::logic_error("cannot cancel an order that is " + std::string(to_string(state_)));
    }
    state_ = OrderState::cancelled;
}
// [/snippet:transitions]

}  // namespace lld::lifecycle
