#include "show.hpp"

#include <algorithm>
#include <iterator>
#include <set>
#include <stdexcept>
#include <utility>

namespace tickets {

Show::Show(ShowId id, int rows, int seats_per_row, Cents price_per_seat, const Clock& clock,
           std::chrono::seconds hold_for)
    : id_(std::move(id)),
      rows_(rows),
      seats_per_row_(seats_per_row),
      price_per_seat_(price_per_seat),
      clock_(clock),
      hold_for_(hold_for) {
    if (rows < 1 || rows > 26 || seats_per_row < 1 || seats_per_row > 99) {
        throw std::invalid_argument("a show has 1 to 26 rows of 1 to 99 seats");
    }
    if (price_per_seat < 0 || hold_for.count() <= 0) {
        throw std::invalid_argument("price must not be negative, hold time must be positive");
    }
    // Every seat starts available with no holder (Seat's default).
    seats_.resize(static_cast<std::size_t>(rows * seats_per_row));
}

bool Show::contains(SeatId seat) const {
    // Rows are letters from 'A'; a char compares with an int as its code.
    return seat.row >= 'A' && seat.row < 'A' + rows_ && seat.number >= 1 &&
           seat.number <= seats_per_row_;
}

std::size_t Show::index_of(SeatId seat) const {
    // Seats are stored row by row, so seat B3 in rows of 10 is at
    // 1 * 10 + 2 = 12. Only called for a seat that contains() accepted.
    return static_cast<std::size_t>((seat.row - 'A') * seats_per_row_ + (seat.number - 1));
}

// [snippet:expire]
// Lazy expiry: called, under the lock, at the start of every public
// function that reads or changes seats or holds, with two exceptions: the
// test check invariants_hold, and abandon_confirm, which only turns paying
// back into active (the next call expires that hold if its time has
// passed). A hold lasts up to, but not including, its expiry instant, so
// at exactly expires_at it is gone. A hold whose payment is in flight
// (paying) expires too; finish_confirm then sees that, and asks for a
// refund if the charge was approved.
void Show::expire_due(TimePoint now) {
    for (auto& entry : holds_) {
        HoldRecord& record = entry.second;
        const bool live =
            record.status == HoldStatus::active || record.status == HoldStatus::paying;
        if (live && now >= record.hold.expires_at) {
            free_seats(record.hold);
            record.status = HoldStatus::expired;
        }
    }
}
// [/snippet:expire]

// Only called for a live (active or paying) hold, whose seats are all held
// by it, so each release is a legal held -> available move.
void Show::free_seats(const Hold& hold) {
    for (const SeatId seat : hold.seats) seat_at(seat).release();
}

// [snippet:hold]
HoldResult Show::hold(const std::vector<SeatId>& seats) {
    // lock_guard locks here and unlocks when the function returns, by any
    // path. Everything until then is one atomic step for this show.
    const std::lock_guard lock(mutex_);
    const TimePoint now = clock_.now();
    expire_due(now);
    if (seats.empty()) return HoldError::no_seats;

    // Pass 1: check every seat and change nothing. An early return here
    // leaves the show exactly as it was, which is what makes a hold of
    // several seats all-or-nothing.
    std::set<SeatId> seen;
    for (const SeatId seat : seats) {
        if (!contains(seat)) return HoldError::unknown_seat;
        // insert returns {position, inserted}; false means a repeat.
        if (!seen.insert(seat).second) return HoldError::duplicate_seat;
        switch (seat_at(seat).state()) {
            case SeatState::available: break;
            case SeatState::held: return HoldError::seat_held;
            case SeatState::booked: return HoldError::seat_booked;
        }
    }

    // Pass 2: every seat was free and, because the lock is still held, no
    // other thread can have taken one since pass 1. Mark them all.
    return place_hold(seats, now);
}
// [/snippet:hold]

// Records a new hold and marks every seat held by it. The caller has the
// lock and has checked that every seat exists, is listed once, and is free.
// Only the two lines that make the record allocate, and they come first, so
// if one throws (out of memory), no seat has been marked yet.
HoldResult Show::place_hold(const std::vector<SeatId>& seats, TimePoint now) {
    const HoldId new_id{next_hold_++};
    const Hold made{new_id, id_, seats, now + hold_for_,
                    price_per_seat_ * static_cast<Cents>(seats.size())};
    holds_.emplace(new_id, HoldRecord{made, HoldStatus::active});
    for (const SeatId seat : seats) seat_at(seat).hold(new_id);
    return made;
}

bool Show::is_free(SeatId seat) const {
    return seats_[index_of(seat)].state() == SeatState::available;
}

// [snippet:hold-group]
HoldResult Show::hold_group(GroupRequest group) {
    // One lock for choosing and marking: between "these seats are free" and
    // "these seats are held" no other thread can take one of them. Choosing
    // first and then calling hold() would never double-book (hold checks
    // again), but another thread could take a chosen seat in between, and
    // the group would be refused even though other seats were free.
    const std::lock_guard lock(mutex_);
    const TimePoint now = clock_.now();
    expire_due(now);  // so seats of expired holds count as free
    if (group.size < 1) return HoldError::invalid_group_size;
    if (group.adjacent && group.size > seats_per_row_) return HoldError::group_wider_than_row;

    const std::optional<std::vector<SeatId>> chosen =
        group.adjacent ? first_block(group.size) : first_free(group.size);
    if (!chosen) return group.adjacent ? HoldError::no_adjacent_block : HoldError::not_enough_seats;
    return place_hold(*chosen, now);
}

// The adjacent rule. Walks each row from seat 1, counting free seats in a
// row ("run"); a taken seat resets the count to 0. The first time the run
// reaches size, the block is the size seats ending here. Rows are tried
// front to back, so the earliest row wins, and within it the lowest seats.
std::optional<std::vector<SeatId>> Show::first_block(int size) const {
    for (int row = 0; row < rows_; ++row) {
        const char letter = static_cast<char>('A' + row);
        int run = 0;  // starts again in each row: a block never spans two rows
        for (int number = 1; number <= seats_per_row_; ++number) {
            run = is_free({letter, number}) ? run + 1 : 0;
            if (run == size) {
                std::vector<SeatId> block;
                // The block ending at number starts size - 1 seats earlier.
                for (int first = number - size + 1; first <= number; ++first) {
                    block.push_back({letter, first});
                }
                return block;
            }
        }
    }
    return std::nullopt;  // no row has size free seats side by side
}

// The not-adjacent rule: the first size free seats in row order.
std::optional<std::vector<SeatId>> Show::first_free(int size) const {
    std::vector<SeatId> picked;
    for (int row = 0; row < rows_; ++row) {
        for (int number = 1; number <= seats_per_row_; ++number) {
            const SeatId seat{static_cast<char>('A' + row), number};
            if (!is_free(seat)) continue;
            picked.push_back(seat);
            if (std::ssize(picked) == size) return picked;
        }
    }
    return std::nullopt;  // fewer free seats than the group needs
}
// [/snippet:hold-group]

bool Show::release(HoldId hold_id) {
    const std::lock_guard lock(mutex_);
    expire_due(clock_.now());
    const auto found = holds_.find(hold_id);
    if (found == holds_.end()) return false;
    HoldRecord& record = found->second;
    if (record.status != HoldStatus::active && record.status != HoldStatus::paying) return false;
    free_seats(record.hold);
    record.status = HoldStatus::released;
    return true;
}

// Stores the final answer for a request id, so a repeat gets the same one,
// and wakes any caller waiting in begin_confirm for this answer.
ConfirmResult Show::decide(const RequestId& request, HoldId hold_id, ConfirmResult result) {
    requests_.insert_or_assign(request, RequestRecord{hold_id, result});
    done_.notify_all();
    return result;
}

// [snippet:begin-confirm]
std::variant<ConfirmResult, Show::PaymentDue> Show::begin_confirm(const RequestId& request,
                                                                  HoldId hold_id) {
    // unique_lock, not lock_guard, because wait below must unlock and
    // relock it.
    std::unique_lock lock(mutex_);

    // Idempotency first. If this request id is being paid for right now by
    // another thread (record with no result yet), wait until it is decided.
    // wait unlocks while asleep, relocks on waking, and re-checks the
    // condition each time, so a spurious wake-up just waits again.
    done_.wait(lock, [&] {
        const auto seen = requests_.find(request);
        return seen == requests_.end() || seen->second.result.has_value();
    });
    if (const auto seen = requests_.find(request); seen != requests_.end()) {
        // The id was used before: give the same answer, booking or refusal,
        // and never charge again. The same id for another hold is a client
        // bug; refuse it and leave the stored answer alone.
        if (seen->second.hold != hold_id) return ConfirmResult{ConfirmError::request_reused};
        return *seen->second.result;
    }

    expire_due(clock_.now());
    const auto found = holds_.find(hold_id);
    if (found == holds_.end()) return decide(request, hold_id, ConfirmError::unknown_hold);
    HoldRecord& record = found->second;
    switch (record.status) {
        case HoldStatus::active: break;
        // Not stored with decide: the other payment may still fail, so this
        // request id may be retried later and get a different answer.
        case HoldStatus::paying: return ConfirmResult{ConfirmError::payment_in_progress};
        case HoldStatus::expired: return decide(request, hold_id, ConfirmError::hold_expired);
        case HoldStatus::released: return decide(request, hold_id, ConfirmError::hold_released);
        case HoldStatus::confirmed:
            return decide(request, hold_id, ConfirmError::already_confirmed);
    }

    // Claim the hold for this request: paying stops a second request id
    // from charging for the same seats, and the empty result makes repeats
    // of this request id wait above.
    record.status = HoldStatus::paying;
    requests_.insert_or_assign(request, RequestRecord{hold_id, std::nullopt});
    return PaymentDue{record.hold.amount};
}
// [/snippet:begin-confirm]

// [snippet:finish-confirm]
Show::Finished Show::finish_confirm(const RequestId& request, HoldId hold_id,
                                    const PaymentResult& paid) {
    const std::lock_guard lock(mutex_);
    expire_due(clock_.now());
    // at() cannot throw here: begin_confirm found this hold, and records
    // are never erased.
    HoldRecord& record = holds_.at(hold_id);

    // The re-check that closes the race. The lock was free during the
    // charge, so the hold may have expired meanwhile (and its seats been
    // held by another customer), or been released. Only a hold that is
    // still `paying` still owns its seats; anything else must not book.
    const bool still_ours = record.status == HoldStatus::paying;

    if (!paid.approved) {
        // No money was taken. Give the seats back now rather than leave
        // them blocked until the hold expires.
        if (still_ours) {
            free_seats(record.hold);
            record.status = HoldStatus::released;
        }
        return {decide(request, hold_id, ConfirmError::payment_declined), false};
    }
    if (!still_ours) {
        // Money was taken for seats this customer no longer has: refund.
        return {decide(request, hold_id, ConfirmError::hold_lost_during_payment), true};
    }

    for (const SeatId seat : record.hold.seats) seat_at(seat).book();
    record.status = HoldStatus::confirmed;
    Booking booking{next_booking_++, id_, hold_id, record.hold.seats, record.hold.amount,
                    paid.reference};
    return {decide(request, hold_id, std::move(booking)), false};
}
// [/snippet:finish-confirm]

void Show::abandon_confirm(const RequestId& request, HoldId hold_id) {
    const std::lock_guard lock(mutex_);
    // Forget the request, so a retry with the same id starts again, and
    // give the hold back to the customer if it is still paying: no call has
    // expired or released it meanwhile. There is no expire_due here, so a
    // hold already past its time becomes active, and the next call expires it.
    requests_.erase(request);
    const auto found = holds_.find(hold_id);
    if (found != holds_.end() && found->second.status == HoldStatus::paying) {
        found->second.status = HoldStatus::active;
    }
    done_.notify_all();  // waiters for this request id re-check and go on
}

std::optional<SeatState> Show::state_of(SeatId seat) {
    const std::lock_guard lock(mutex_);
    expire_due(clock_.now());
    if (!contains(seat)) return std::nullopt;
    return seat_at(seat).state();
}

std::size_t Show::count(SeatState state) {
    const std::lock_guard lock(mutex_);
    expire_due(clock_.now());
    // A lambda that captures state by value: true for each matching seat.
    return static_cast<std::size_t>(std::count_if(
        seats_.begin(), seats_.end(), [state](const Seat& seat) { return seat.state() == state; }));
}

bool Show::invariants_hold() const {
    const std::lock_guard lock(mutex_);
    const auto lists = [](const Hold& hold, SeatId seat) {
        return std::find(hold.seats.begin(), hold.seats.end(), seat) != hold.seats.end();
    };
    // Every seat agrees with its holder's record.
    for (int row = 0; row < rows_; ++row) {
        for (int number = 1; number <= seats_per_row_; ++number) {
            const SeatId here{static_cast<char>('A' + row), number};
            const Seat& seat = seats_[index_of(here)];
            if (seat.state() == SeatState::available) {
                if (seat.holder() != HoldId{}) return false;
                continue;
            }
            const auto found = holds_.find(seat.holder());
            if (found == holds_.end() || !lists(found->second.hold, here)) return false;
            const HoldStatus status = found->second.status;
            const bool live = status == HoldStatus::active || status == HoldStatus::paying;
            if (seat.state() == SeatState::held && !live) return false;
            if (seat.state() == SeatState::booked && status != HoldStatus::confirmed) return false;
        }
    }
    // Every live or confirmed hold still owns each of its seats.
    for (const auto& entry : holds_) {
        const HoldRecord& record = entry.second;
        if (record.status == HoldStatus::expired || record.status == HoldStatus::released) continue;
        for (const SeatId seat : record.hold.seats) {
            if (seats_[index_of(seat)].holder() != entry.first) return false;
        }
    }
    return true;
}

}  // namespace tickets
