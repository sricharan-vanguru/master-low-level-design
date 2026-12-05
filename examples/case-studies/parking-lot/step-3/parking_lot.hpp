#pragma once

// Step 3, change 1: the car park has several floors, and a floor can be
// closed. Only this file and parking_lot.cpp differ from step 2.

#include "fees.hpp"
#include "payments.hpp"
#include "spot.hpp"
#include "ticket.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace parking {

// [snippet:plan]
// One spot as the operator describes it. Floors are numbered from 0, the
// ground floor.
// The car park is now built from a list of these, one per spot, in spot
// number order: entry n of the list is spot n. The floors can come in any
// order, and a floor exists simply because some spot names it.
struct SpotPlan {
    int floor;
    SpotSize size;
};

// What enter hands back to the entrance: the ticket, the spot, and now
// also the floor, copied from the spot's plan entry.
struct Admission {
    TicketId ticket;
    SpotId spot;
    int floor;  // so the entrance can say where to drive
};
// [/snippet:plan]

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
    ParkingLot(const std::vector<SpotPlan>& spots, std::shared_ptr<const FeeRule> rule,
               Payments& payments);

    std::optional<Admission> enter(VehicleKind vehicle, Time now);                 // UC-1
    std::optional<std::int64_t> amount_due(TicketId ticket, Time now) const;      // UC-2
    PayResult pay(TicketId ticket, const std::string& card_token, Time now);       // UC-2
    ExitResult exit(TicketId ticket, Time now);                                    // UC-3
    void set_rule(std::shared_ptr<const FeeRule> rule);                            // UC-4
    int free_spots(SpotSize size) const;             // FR-3: open floors only
    int free_spots(int floor, SpotSize size) const;  // FR-8: one floor's board

    // FR-9: a closed floor gets no new vehicles; those parked there can
    // still leave. Both throw std::invalid_argument for a floor with no spots.
    void close_floor(int floor);
    void open_floor(int floor);

private:
    struct Spot {
        int floor;
        SpotSize size;
        std::optional<TicketId> ticket;  // the ticket parked here, if any
    };

    std::optional<SpotId> choose_spot(VehicleKind vehicle) const;  // FR-2
    std::optional<std::size_t> index_of(TicketId ticket) const;  // nothing if unknown
    void check_floor(int floor) const;


    std::vector<Spot> spots_;      // spot n is spots_[n - 1]
    std::vector<Ticket> tickets_;  // ticket n is tickets_[n - 1]; kept after exit
    std::set<int> closed_floors_;

    std::shared_ptr<const FeeRule> rule_;  // for new entries; never null
    Payments& payments_;                   // not owned
};
// [/snippet:lot]

}  // namespace parking
