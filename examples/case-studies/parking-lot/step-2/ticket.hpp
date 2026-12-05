#pragma once

// Step 2: one stay, from entry to exit, and the rules about its payments.

#include "fees.hpp"
#include "spot.hpp"

#include <chrono>
#include <compare>
#include <cstdint>
#include <memory>
#include <optional>

namespace parking {

// The car park's server clock, in UTC, so daylight saving never makes a
// stay longer or shorter than it was.
using Time = std::chrono::sys_seconds;

// The number printed on the ticket, from 1.
struct TicketId {
    int value;
    friend auto operator<=>(TicketId, TicketId) = default;
};

enum class TicketState { active, paid, exited };

// [snippet:ticket]
// Holds the facts of one stay and enforces its lifecycle (FR-6, FR-7):
// active -> paid -> exited. A paid ticket can pay again if more is due
// once its exit window has closed, and a ticket with nothing due at all
// (a price of 0) can exit without paying. Shares its fee rule with the lot and with every other
// ticket issued under the same rule, so the rule stays alive as long as
// any of them needs it (FR-4).
class Ticket {
public:
    // How long a ticket may stay inside after paying before it owes more
    // (FR-7). One value for every ticket (static), fixed at compile time
    // (constexpr), with its unit in its type (std::chrono::minutes).
    static constexpr std::chrono::minutes exit_window{15};

    // Throws std::invalid_argument if rule is null.
    // `rule` is a std::shared_ptr: a pointer that shares ownership. Every
    // copy counts as one owner, and the FeeRule is destroyed only when the
    // last owner lets go. The ticket takes the parameter by value and moves
    // it into rule_, so the caller's copy becomes this ticket's share.
    // `const FeeRule` means the ticket can use the rule but not change it.
    // Every ticket starts active, with nothing paid.
    Ticket(TicketId id, VehicleKind vehicle, SpotId spot, Time entered,
           std::shared_ptr<const FeeRule> rule);

    TicketId id() const { return id_; }
    VehicleKind vehicle() const { return vehicle_; }
    SpotId spot() const { return spot_; }
    TicketState state() const { return state_; }
    std::int64_t paid_cents() const { return paid_cents_; }

    // The fee for the stay so far, minus what has been paid. 0 while the
    // exit window is open, and after exit. Throws std::invalid_argument
    // if now is before entry.
    // Also throws std::logic_error if the rule would make the amount
    // negative (INV-4), which only a rule that breaks its contract can do.
    // Every question below is asked "at time now": the ticket has no clock
    // of its own, so a test can ask about any moment it likes.
    std::int64_t amount_due(Time now) const;

    // Not exited, and something is due.
    bool may_pay(Time now) const;
    // Not exited, and nothing is due.
    bool may_exit(Time now) const;
    // Both may throw what amount_due throws, since they call it.

    // The two functions that change a ticket. Each checks its rule first
    // and throws before changing anything, so a refused call leaves the
    // ticket as it was. ParkingLot checks first, so in a correct program
    // these never throw.
    // Throws std::logic_error unless may_pay(now) and cents == amount_due(now).
    // On success: adds cents to paid_cents_, remembers now as the latest
    // payment time (which opens a new exit window), and sets state paid.
    void record_payment(std::int64_t cents, Time now);
    // Throws std::logic_error unless may_exit(now). On success: state exited.
    void close(Time now);

private:
    TicketId id_;
    VehicleKind vehicle_;
    SpotId spot_;
    Time entered_;
    std::shared_ptr<const FeeRule> rule_;  // the rule in force at entry; never null
    TicketState state_ = TicketState::active;
    std::int64_t paid_cents_ = 0;
    // The latest payment, once there is one. std::optional because a new
    // ticket has no payment time; it holds a value whenever state_ is paid
    // (record_payment sets both together), and once set it is never cleared.
    std::optional<Time> paid_at_;  // the latest payment, once there is one
};
// [/snippet:ticket]

}  // namespace parking
