#pragma once

#include <memory>
#include <optional>
#include <string_view>

// [snippet:status]
// Where an order is in its life, and the things that can happen to it.
// Plain enum class values: no data, no heap, cheap to copy and compare.
enum class OrderStatus { placed, paid, shipped, delivered, cancelled };
enum class OrderEvent { pay, ship, deliver, cancel };

// The word for a status or an event, such as "paid" or "cancel", for
// printing. Two functions share the name `name`; the compiler picks one
// by the argument's type (overloading). std::string_view is a read-only
// view of text; here it views a string literal, which lives for the
// whole program, so the view never dangles.
std::string_view name(OrderStatus status);
std::string_view name(OrderEvent event);

// The status after `event`, or std::nullopt if `event` is not allowed in `status`.
std::optional<OrderStatus> after(OrderStatus status, OrderEvent event);
// [/snippet:status]

namespace pattern {

// [snippet:state-pattern]
// The State pattern for the same rules: one class per status.
// Each state class answers two questions: "which status am I?" and "what
// state comes after this event?". The rules are spread out, one class
// at a time, instead of sitting together in one function.
class OrderState {
public:
    virtual ~OrderState() = default;
    virtual OrderStatus status() const = 0;
    // The next state, or null if `event` is not allowed in this one.
    // A new state object is made on the heap for every change, and the
    // caller owns it: that is what returning std::unique_ptr says.
    virtual std::unique_ptr<OrderState> on(OrderEvent event) const = 0;
};

// One class per status. status() names it; on() is written in the .cpp
// file: placed accepts pay or cancel, paid accepts ship or cancel, and
// shipped accepts only deliver.
class Placed final : public OrderState {
public:
    OrderStatus status() const override { return OrderStatus::placed; }
    std::unique_ptr<OrderState> on(OrderEvent event) const override;
};

class Paid final : public OrderState {
public:
    OrderStatus status() const override { return OrderStatus::paid; }
    std::unique_ptr<OrderState> on(OrderEvent event) const override;
};

class Shipped final : public OrderState {
public:
    OrderStatus status() const override { return OrderStatus::shipped; }
    std::unique_ptr<OrderState> on(OrderEvent event) const override;
};

// The two final states refuse every event, so on() always returns null.
// The parameter has no name because it is never used.
class Delivered final : public OrderState {
public:
    OrderStatus status() const override { return OrderStatus::delivered; }
    std::unique_ptr<OrderState> on(OrderEvent) const override { return nullptr; }
};

class Cancelled final : public OrderState {
public:
    OrderStatus status() const override { return OrderStatus::cancelled; }
    std::unique_ptr<OrderState> on(OrderEvent) const override { return nullptr; }
};

// The order itself: it owns exactly one current state object and swaps in
// a new one each time an allowed event arrives.
class Order {
public:
    Order();  // starts placed

    // Moves to the next state and returns true, or returns false and stays.
    // It asks the current state for the next one; a null answer means
    // "refused", and the current state is kept.
    bool handle(OrderEvent event);
    OrderStatus status() const;

private:
    // Never null, unless moved from; do not call handle or status on a moved-from Order.
    // The unique_ptr owns the state: replacing it deletes the old one.
    std::unique_ptr<OrderState> state_;
};
// [/snippet:state-pattern]

}  // namespace pattern
