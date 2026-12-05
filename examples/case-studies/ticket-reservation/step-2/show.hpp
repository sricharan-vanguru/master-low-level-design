#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <variant>
#include <vector>

#include "booking.hpp"
#include "clock.hpp"
#include "payment.hpp"
#include "seat.hpp"

namespace tickets {

// [snippet:show]
// One performance: its seats, the holds on them, and the confirm requests
// seen so far. Every public function that reads or changes them takes the
// show's one mutex for its whole body (begin_confirm lets go of it only
// while it waits; see there), so each call is atomic with respect to every
// other call on the same show: two customers can never both see a seat as
// free and both take it. id, rows, and seats_per_row need no lock: they
// never change after construction.
//
// Why one mutex per show, and not one per seat or one for the whole
// service: a hold of several seats must check and mark all of them as one
// step, and one lock per show makes that trivial, with no lock ordering to
// get wrong. Different shows do not share a lock, so they never wait for
// each other. The cost is that two customers of the same show wait for
// each other briefly; every locked step is work in memory (at most a walk
// over the show's seats and hold records) and never a network call, so the
// wait is short.
//
// The show reads the clock itself, inside the lock, at the start of every
// call, so a decision is always made with the time it is made at. Expiry
// is lazy: there is no timer thread. Each call that acts on seats or holds
// first expires every hold whose time has passed (expire_due), so no
// decision is made on a stale hold (abandon_confirm, which only hands a
// hold back, is the one exception; see expire_due).
//
// A Show is neither copyable nor movable (it owns a mutex);
// BookingService keeps each one in a std::unique_ptr.
class Show {
public:
    // Throws std::invalid_argument unless 1 <= rows <= 26,
    // 1 <= seats_per_row <= 99, price_per_seat >= 0, and hold_for > 0.
    // The clock is not owned and must outlive the show.
    Show(ShowId id, int rows, int seats_per_row, Cents price_per_seat, const Clock& clock,
         std::chrono::seconds hold_for);

    [[nodiscard]] const ShowId& id() const { return id_; }
    [[nodiscard]] int rows() const { return rows_; }
    [[nodiscard]] int seats_per_row() const { return seats_per_row_; }

    // Holds every seat in seats until now + hold_for, or none of them.
    // Refuses no_seats, unknown_seat, duplicate_seat, seat_held, or
    // seat_booked; a refusal changes nothing.
    HoldResult hold(const std::vector<SeatId>& seats);

    // Step 2: chooses group.size free seats and holds them, all or none.
    // The result is an ordinary Hold, so everything after this (expiry,
    // release, confirm, payment, idempotency) treats the group as one unit
    // with no extra code. The rule for which seats:
    //   adjacent:     the lowest-numbered run of group.size free seats in
    //                 the earliest row that has one (front rows first).
    //   not adjacent: the first group.size free seats in row order
    //                 A1, A2, ..., B1, ... (possibly spread over rows).
    // Refuses invalid_group_size, group_wider_than_row, not_enough_seats,
    // or no_adjacent_block; a refusal changes nothing.
    HoldResult hold_group(GroupRequest group);

    // Gives the seats of a hold back. Returns false, and changes nothing, if
    // the hold is unknown, expired, released, or confirmed. A hold being
    // paid for can be released; its payment is then refunded.
    bool release(HoldId hold_id);

    // Confirming is split in two around the payment, so the lock is not held
    // while the gateway is called. BookingService::confirm calls
    //   begin_confirm  -> either a final answer, or PaymentDue
    //   (the charge, with no lock held)
    //   finish_confirm -> the final answer, and whether to refund
    // If the charge throws, it calls abandon_confirm instead of finish.
    struct PaymentDue {
        Cents amount = 0;
    };
    std::variant<ConfirmResult, PaymentDue> begin_confirm(const RequestId& request,
                                                          HoldId hold_id);
    struct Finished {
        ConfirmResult result;
        bool refund = false;  // true: the charge succeeded but must be given back
    };
    Finished finish_confirm(const RequestId& request, HoldId hold_id, const PaymentResult& paid);
    void abandon_confirm(const RequestId& request, HoldId hold_id);

    // The seat's state after expiring due holds; std::nullopt if no such seat.
    std::optional<SeatState> state_of(SeatId seat);
    // How many seats are in the given state, after expiring due holds.
    std::size_t count(SeatState state);

    // For tests: true if every held or booked seat belongs to a hold that
    // lists it and is in a matching status, and every active, paying, or
    // confirmed hold still owns all of its seats.
    [[nodiscard]] bool invariants_hold() const;

private:
    // What happened to a hold. A hold record is kept after it ends, so a
    // late confirm can be told why it failed (expired, released) rather
    // than just "unknown". In this teaching version records are never
    // deleted; a real service would delete old ones after a while.
    enum class HoldStatus { active, paying, expired, released, confirmed };
    struct HoldRecord {
        Hold hold;
        HoldStatus status = HoldStatus::active;
    };
    // One per confirm request id. result is empty while that request's
    // payment is in flight, and set for good once the request is decided.
    // (abandon_confirm erases the record of a request whose charge threw.)
    struct RequestRecord {
        HoldId hold;
        std::optional<ConfirmResult> result;
    };

    // The private helpers below all expect mutex_ to be locked already.
    [[nodiscard]] bool contains(SeatId seat) const;
    [[nodiscard]] std::size_t index_of(SeatId seat) const;
    Seat& seat_at(SeatId seat) { return seats_[index_of(seat)]; }
    void expire_due(TimePoint now);
    void free_seats(const Hold& hold);
    HoldResult place_hold(const std::vector<SeatId>& seats, TimePoint now);
    [[nodiscard]] bool is_free(SeatId seat) const;
    [[nodiscard]] std::optional<std::vector<SeatId>> first_block(int size) const;
    [[nodiscard]] std::optional<std::vector<SeatId>> first_free(int size) const;
    ConfirmResult decide(const RequestId& request, HoldId hold_id, ConfirmResult result);

    const ShowId id_;
    const int rows_;
    const int seats_per_row_;
    const Cents price_per_seat_;
    const Clock& clock_;
    const std::chrono::seconds hold_for_;

    // mutex_ guards everything below it. done_ wakes callers that are
    // waiting for another call with the same request id to finish.
    mutable std::mutex mutex_;
    std::condition_variable done_;
    std::vector<Seat> seats_;  // row by row: A1, A2, ..., B1, ...
    std::map<HoldId, HoldRecord> holds_;
    std::map<RequestId, RequestRecord> requests_;
    std::uint64_t next_hold_ = 1;
    std::uint64_t next_booking_ = 1;
};
// [/snippet:show]

}  // namespace tickets
