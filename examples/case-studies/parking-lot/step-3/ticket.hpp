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
    static constexpr std::chrono::minutes exit_window{15};

    // Throws std::invalid_argument if rule is null.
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
    std::int64_t amount_due(Time now) const;

    // Not exited, and something is due.
    bool may_pay(Time now) const;
    // Not exited, and nothing is due.
    bool may_exit(Time now) const;

    // Throws std::logic_error unless may_pay(now) and cents == amount_due(now).
    void record_payment(std::int64_t cents, Time now);
    // Throws std::logic_error unless may_exit(now).
    void close(Time now);

private:
    TicketId id_;
    VehicleKind vehicle_;
    SpotId spot_;
    Time entered_;
    std::shared_ptr<const FeeRule> rule_;  // the rule in force at entry; never null
    TicketState state_ = TicketState::active;
    std::int64_t paid_cents_ = 0;
    std::optional<Time> paid_at_;  // the latest payment, once there is one
};
// [/snippet:ticket]

}  // namespace parking
