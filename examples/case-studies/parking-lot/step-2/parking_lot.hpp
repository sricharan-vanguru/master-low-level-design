#pragma once

// Step 2: the lot issues tickets, takes payments, and opens the exit.

#include "fees.hpp"
#include "payments.hpp"
#include "spot.hpp"
#include "ticket.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace parking {

struct Admission {
    TicketId ticket;
    SpotId spot;
};

enum class PayStatus { paid, declined, nothing_due, used, unknown_ticket };
struct PayResult {
    PayStatus status;
    std::int64_t charged_cents = 0;
};

enum class ExitStatus { opened, payment_needed, used, unknown_ticket };
struct ExitResult {
    ExitStatus status;
    std::int64_t due_cents = 0;  // set when status is payment_needed
};

// [snippet:lot]
// The orchestrator: owns the spots and the tickets, decides which spot a
// vehicle gets, and runs each use case. Not thread-safe: the car park's
// server handles one request at a time (an assumption in the scope).
class ParkingLot {
public:
    // payments is not owned and must outlive the lot. Throws
    // std::invalid_argument if rule is null.
    // `spots` is the plan, one size per spot, copied in with every spot
    // free. `rule` is the first fee rule; the lot becomes one of its
    // owners. `payments` is a plain reference (&): the lot only uses the
    // provider, so whoever created it must keep it alive longer.
    ParkingLot(const std::vector<SpotSize>& spots, std::shared_ptr<const FeeRule> rule,
               Payments& payments);

    // The use cases. Expected refusals (car park full, card declined,
    // unknown ticket, money due) are returned as values, not thrown: an
    // empty optional, or a status in PayResult or ExitResult. Every `now`
    // comes from the caller, which keeps the tests free of a real clock.
    // A `now` before a ticket's entry is a caller's bug: amount_due, pay,
    // and exit then let std::invalid_argument from the ticket through.
    // enter: a ticket and a spot, or nothing if no fitting spot is free.
    // amount_due: nothing for an unknown ticket number. set_rule: changes
    // the rule for later entries only; throws std::invalid_argument if null.
    std::optional<Admission> enter(VehicleKind vehicle, Time now);                 // UC-1
    std::optional<std::int64_t> amount_due(TicketId ticket, Time now) const;      // UC-2
    PayResult pay(TicketId ticket, const std::string& card_token, Time now);       // UC-2
    ExitResult exit(TicketId ticket, Time now);                                    // UC-3
    void set_rule(std::shared_ptr<const FeeRule> rule);                            // UC-4
    int free_spots(SpotSize size) const;                                           // FR-3

private:
    // A spot is free when `ticket` is empty. It stores the ticket's number,
    // not a pointer to it: a pointer into tickets_ would dangle as soon as
    // the vector grew and moved its elements to a new block of memory.
    struct Spot {
        SpotSize size;
        std::optional<TicketId> ticket;  // the ticket parked here, if any
    };

    // The step 1 search, with "free" now meaning "holds no ticket". Only
    // chooses; enter marks the spot.
    std::optional<SpotId> choose_spot(VehicleKind vehicle) const;  // FR-2
    // Turns a ticket number into its position in tickets_ (number - 1),
    // after checking that the number was really issued.
    std::optional<std::size_t> index_of(TicketId ticket) const;  // nothing if unknown

    // Everything the lot owns is held by value in vectors, so nothing needs
    // freeing by hand. Tickets are never removed, which is what keeps
    // "ticket n is tickets_[n - 1]" true and lets exit report a used ticket.
    std::vector<Spot> spots_;      // spot n is spots_[n - 1]
    std::vector<Ticket> tickets_;  // ticket n is tickets_[n - 1]; kept after exit
    std::shared_ptr<const FeeRule> rule_;  // for new entries; never null
    // A reference member: it must be bound in the constructor and can never
    // be pointed at another provider afterwards.
    Payments& payments_;                   // not owned
};
// [/snippet:lot]

}  // namespace parking
