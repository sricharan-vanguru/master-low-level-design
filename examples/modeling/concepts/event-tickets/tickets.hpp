// MOD-07 example, second iteration: the classes that the behaviour needs.
//
// Ownership: BoxOffice owns every Event and every issued ticket record by
// value, in maps keyed by ID; nothing holds a pointer to them. Thread
// safety: none.
#pragma once

#include <compare>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace lld::concepts {

// [snippet:values]
// Times are whole hours since the box office opened: enough for "24 hours
// before". A real system would use std::chrono.
// `using Hour = int;` is only a second name for int (an alias). It makes
// signatures readable, but the compiler still accepts any int as an Hour.
using Hour = int;

// Three ID types, each a struct wrapping an int. Because they are different
// types, passing a TicketNumber where an EventId is expected will not
// compile. The defaulted operator<=> (the "spaceship" operator) asks the
// compiler to write ==, <, >, and the rest by comparing `value`; std::map
// needs `<` to keep its keys sorted. `friend` lets it be declared inside the
// struct while still being a free function.
struct EventId {
    int value;
    friend auto operator<=>(const EventId&, const EventId&) = default;
};

struct TicketNumber {
    int value;
    friend auto operator<=>(const TicketNumber&, const TicketNumber&) = default;
};

struct CustomerId {
    int value;
    friend auto operator<=>(const CustomerId&, const CustomerId&) = default;
};

// What the box office reports for one event: a value, computed when asked.
// Money is a whole number of cents, so there is no rounding. std::int64_t is
// a 64-bit integer, large enough for any realistic revenue.
struct SalesSummary {
    int sold = 0;
    int remaining = 0;
    std::int64_t revenue_cents = 0;
};
// [/snippet:values]

// [snippet:event]
// An event with general admission: seats are interchangeable, so a count
// is enough. Invariant: 0 <= sold() <= capacity().
class Event {
public:
    // Throws std::invalid_argument if capacity < 1 or the price is negative,
    // so every Event starts valid, with no seats sold. A price of 0 (a free
    // event) is allowed.
    Event(std::string title, Hour starts_at, int capacity, std::int64_t price_cents);

    [[nodiscard]] const std::string& title() const noexcept { return title_; }
    [[nodiscard]] Hour starts_at() const noexcept { return starts_at_; }
    [[nodiscard]] std::int64_t price_cents() const noexcept { return price_cents_; }
    [[nodiscard]] int capacity() const noexcept { return capacity_; }
    [[nodiscard]] int sold() const noexcept { return sold_; }
    [[nodiscard]] int remaining() const noexcept { return capacity_ - sold_; }

    // Marks `count` seats as sold, all or nothing.
    // Returns false, changing nothing, if count < 1 or fewer than `count`
    // seats remain. [[nodiscard]]: a caller that ignores a false would sell
    // tickets for seats it did not get.
    [[nodiscard]] bool reserve(int count) noexcept;
    // Gives one sold seat back. Does nothing if no seats are sold.
    void release_one() noexcept;

    // These two are the only functions that change sold_, and both keep it
    // between 0 and capacity_: that is how the invariant is kept.

private:
    std::string title_;
    Hour starts_at_;
    int capacity_;
    std::int64_t price_cents_;
    int sold_ = 0;
};
// [/snippet:event]

// [snippet:box-office]
// The result of sell: what happened, plus the ticket numbers the buyer needs
// next. The enum is nested, so it is written Sale::Result::sold.
struct Sale {
    enum class Result { sold, no_such_event, too_late, not_enough_seats };
    Result result;
    std::vector<TicketNumber> tickets;  // empty unless sold
};

// The result of take_back: what happened, plus the refund amount.
struct Return {
    enum class Result { refunded, no_such_ticket, too_late };
    Result result;
    std::int64_t refund_cents = 0;  // zero unless refunded
};

// The coordinator. It owns every Event and every ticket record, and applies
// the rules that need an event, a ticket, and the current time together.
class BoxOffice {
public:
    // The return deadline as a named constant: one value for the whole class
    // (`static`), fixed when the program is compiled (`constexpr`).
    static constexpr Hour hours_before_start_to_return = 24;

    // Takes the event by value and keeps it, under `id`.
    // Throws std::invalid_argument if the ID is already used.
    void add_event(EventId id, Event event);

    // Sells `quantity` tickets in one go, or none. Sales close when the
    // event starts. Throws std::invalid_argument if quantity < 1.
    [[nodiscard]] Sale sell(EventId event, CustomerId customer, int quantity, Hour now);
    // Full refund up to 24 hours before the event starts: at hour
    // starts_at - 24 itself it is still allowed, one hour later it is not.
    // A returned ticket is forgotten, so returning it again reports
    // no_such_ticket.
    [[nodiscard]] Return take_back(TicketNumber ticket, Hour now);
    // The event's totals, or std::nullopt (an empty optional) if there is no
    // event with that ID.
    [[nodiscard]] std::optional<SalesSummary> summary(EventId event) const;

private:
    struct IssuedTicket {  // the record of a sale; no behaviour of its own
        EventId event;
        CustomerId customer;
    };

    // Everything owned by value and found by ID: nothing holds a pointer
    // that could dangle when a map changes.
    std::map<EventId, Event> events_;
    std::map<TicketNumber, IssuedTicket> tickets_;  // only tickets not yet returned
    int next_ticket_ = 1;  // the number the next ticket sold will get
};
// [/snippet:box-office]

}  // namespace lld::concepts
