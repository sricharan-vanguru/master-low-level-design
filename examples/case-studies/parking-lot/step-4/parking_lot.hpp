#pragma once

// Step 4, change 2: some spots have electric chargers. This file,
// parking_lot.cpp, and the ticket differ from step 3.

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
struct SpotPlan {
    int floor;
    SpotSize size;
    // A default member value: a plan entry written as {0, SpotSize::large}
    // leaves out the third value and gets `false`, an ordinary spot.
    bool charger = false;  // added in change 2; older plans still compile
};

// What the driver asks for at the entrance (FR-10). An enum, not a bool,
// so a call reads enter(kind, now, Charging::wanted).
enum class Charging { not_needed, wanted };

// What enter hands back. `charging` is true only when the driver asked to
// charge and the chosen spot has a charger; a driver who did not ask, but
// was sent to a charger spot because no ordinary one was free, gets false.
struct Admission {
    TicketId ticket;
    SpotId spot;
    int floor;  // so the entrance can say where to drive
    bool charging = false;  // false if the driver wanted a charger and none was free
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

    std::optional<Admission> enter(VehicleKind vehicle, Time now,
                                   Charging charging = Charging::not_needed);      // UC-1
    std::optional<std::int64_t> amount_due(TicketId ticket, Time now) const;      // UC-2
    std::optional<Fee> fee(TicketId ticket, Time now) const;                       // FR-11

    PayResult pay(TicketId ticket, const std::string& card_token, Time now);       // UC-2
    ExitResult exit(TicketId ticket, Time now);                                    // UC-3
    void set_rule(std::shared_ptr<const FeeRule> rule);                            // UC-4
    // FR-11: for vehicles that enter from now on. Starts at 0. Throws
    // std::invalid_argument if negative.
    void set_charging_price(std::int64_t cents_per_started_hour);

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
        bool charger;
        std::optional<TicketId> ticket;  // the ticket parked here, if any
    };

    std::optional<SpotId> choose_spot(VehicleKind vehicle, Charging charging) const;  // FR-2, FR-10
    std::optional<SpotId> best_spot(SpotSize size, bool charger) const;
    std::optional<std::size_t> index_of(TicketId ticket) const;  // nothing if unknown
    void check_floor(int floor) const;


    std::vector<Spot> spots_;      // spot n is spots_[n - 1]
    std::vector<Ticket> tickets_;  // ticket n is tickets_[n - 1]; kept after exit
    std::set<int> closed_floors_;

    std::shared_ptr<const FeeRule> rule_;  // for new entries; never null
    std::int64_t charging_cents_per_hour_ = 0;  // for new entries
    Payments& payments_;                   // not owned
};
// [/snippet:lot]

}  // namespace parking
