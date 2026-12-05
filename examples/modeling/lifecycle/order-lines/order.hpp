// MOD-05 example: multiplicities chosen as C++ types, and an order's
// lifecycle as a small state machine.
//
// Ownership: an Order owns its lines, its coupon, and its tracking number by
// value (composition). It refers to its customer by ID only, so the customer
// object's lifetime does not matter to it. Thread safety: none.
#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lld::lifecycle {

class CustomerId {
public:
    constexpr explicit CustomerId(std::uint32_t value) noexcept : value_(value) {}
    [[nodiscard]] constexpr std::uint32_t value() const noexcept { return value_; }
    friend constexpr auto operator<=>(const CustomerId&, const CustomerId&) noexcept = default;

private:
    std::uint32_t value_;
};

// [snippet:parts]
// One line of an order: which item, how many, and the price of one. Money is
// in whole cents in a 64-bit integer, so sums are exact. A plain struct: the
// Order checks the quantity and price before it creates a line.
struct OrderLine {
    std::string sku;  // the item's stock code
    int quantity = 1;
    std::int64_t unit_price_cents = 0;

    // The line's cost: quantity times unit price. The int quantity is
    // converted to std::int64_t for the multiplication, so it is done in
    // 64 bits.
    [[nodiscard]] std::int64_t total_cents() const noexcept {
        return quantity * unit_price_cents;
    }
};

// A discount code. Order::apply_coupon refuses a percent_off outside 1..100.
struct Coupon {
    std::string code;
    int percent_off = 0;  // 1 to 100
};

// The four stages of an order's life. A new order is a draft; shipped and
// cancelled are final.
enum class OrderState { draft, placed, shipped, cancelled };
// The state's name as text, such as "placed", for printing and for error
// messages.
[[nodiscard]] std::string_view to_string(OrderState state) noexcept;
// [/snippet:parts]

// [snippet:order]
// Invariants:
// - placed or shipped: at least one line;
// - tracking number present exactly when shipped;
// - lines, coupon: changed only while draft.
// A call made in the wrong state throws std::logic_error and changes nothing.
//
// One customer's order. It owns its lines, coupon, and tracking number, and
// moves through its lifecycle only by place, ship, and cancel. Each data
// member's type matches its multiplicity: a plain member for exactly 1,
// std::optional for 0..1, std::vector for 0..*.
class Order {
public:
    // The only way to make an Order needs a CustomerId, so an order without
    // a customer cannot exist. It starts as an empty draft.
    explicit Order(CustomerId customer) noexcept : customer_(customer) {}

    [[nodiscard]] CustomerId customer() const noexcept { return customer_; }
    [[nodiscard]] OrderState state() const noexcept { return state_; }
    [[nodiscard]] const std::vector<OrderLine>& lines() const noexcept { return lines_; }
    [[nodiscard]] const std::optional<Coupon>& coupon() const noexcept { return coupon_; }
    // Empty (no value) until the order is shipped.
    [[nodiscard]] const std::optional<std::string>& tracking() const noexcept { return tracking_; }
    // The sum of the lines' totals, less the coupon's percentage if there is
    // one (the discount is rounded down to a whole cent).
    [[nodiscard]] std::int64_t total_cents() const;

    // While draft. Adding an item already in the order adds to its quantity.
    // (The line keeps the price it was first added with.)
    // Throws std::invalid_argument if quantity <= 0 or the price is negative.
    // "While draft" means: in any other state it throws std::logic_error.
    void add_line(std::string sku, int quantity, std::int64_t unit_price_cents);
    // While draft. Returns false if no line has this sku.
    // std::string_view lets a caller pass a string literal or a std::string
    // without making a copy; the function only reads it.
    bool remove_line(std::string_view sku);
    // While draft. Replaces any earlier coupon.
    // Throws std::invalid_argument unless 1 <= percent_off <= 100.
    void apply_coupon(Coupon coupon);

    // The transitions. Each throws std::logic_error, changing nothing, when
    // called in a state that does not allow it.
    void place();                     // draft -> placed; needs at least one line
    void ship(std::string tracking);  // placed -> shipped
    void cancel();                    // draft or placed -> cancelled

private:
    // Throws std::logic_error, with a message such as "cannot change an
    // order that is placed", unless the order is in the `expected` state.
    void require(OrderState expected, std::string_view action) const;

    CustomerId customer_;                // exactly 1, fixed for life
    OrderState state_ = OrderState::draft;  // every order starts as a draft
    std::vector<OrderLine> lines_;       // 0..* while draft, 1..* after
    std::optional<Coupon> coupon_;       // 0..1
    std::optional<std::string> tracking_;  // 0..1: present exactly when shipped
};
// [/snippet:order]

}  // namespace lld::lifecycle
