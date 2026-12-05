#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "clock.hpp"
#include "codes.hpp"
#include "compartment.hpp"
#include "events.hpp"
#include "parcel.hpp"
#include "types.hpp"

namespace locker {

// [snippet:results]
// What a deposit gives back. A std::variant holds exactly one of its
// types: a Receipt when the parcel went in, or the reason it did not. So
// a caller cannot read a code from a refused deposit by mistake.
struct Receipt {
    ParcelId parcel;
    CompartmentNumber compartment = 0;
    std::string code;  // to be sent to the recipient, not shown to the courier
    TimePoint expires_at;
    bool upgraded = false;  // the compartment is larger than the parcel's size
};
enum class DepositRefusal {
    no_free_compartment,  // no compartment of the parcel's size or larger is free
    no_unique_code,       // the code source kept giving codes already used
};
using DepositResult = std::variant<Receipt, DepositRefusal>;

// What a pickup (or a courier's collection) gives back: which door opened.
struct Opened {
    ParcelId parcel;
    CompartmentNumber compartment = 0;
};
enum class PickupRefusal {
    unknown_code,       // no parcel ever had this code
    code_already_used,  // its parcel has been picked up
    code_expired,       // its parcel's hold time ran out (it may be returned by now)
};
using PickupResult = std::variant<Opened, PickupRefusal>;

[[nodiscard]] std::string_view to_string(DepositRefusal refusal);
[[nodiscard]] std::string_view to_string(PickupRefusal refusal);

// The text for the customer's screen. It is the same for all three
// refusals, on purpose. The exact reason tells a stranger something: "code
// already used" or "code expired" confirms that a code they guessed was
// real. So the bank returns the exact reason to its caller (for the log,
// the tests, and support staff) and the screen shows only this.
[[nodiscard]] std::string_view customer_message(PickupRefusal refusal);
// [/snippet:results]

class CourierAccess;
class CustomerAccess;

// [snippet:bank]
// A bank of compartments, the parcels put in them, and the rules: which
// compartment a parcel gets, its pickup code, and when the code expires.
//
// Ownership: the bank owns its compartments and parcel records, by value.
// It does not own the clock or the code source; whoever builds the bank
// keeps them alive for as long as the bank exists. Nor does it own its
// listeners (see add_listener).
//
// Roles: what a courier may do and what a customer may do are private
// here. Only CourierAccess and CustomerAccess (below) can call them, each
// offering just its own role's operations, so the compiler stops code
// that holds only a CustomerAccess from collecting parcels. Anyone with
// the bank can still make a CourierAccess: checking who the courier is (a
// login, a badge) is out of scope.
class LockerBank {
public:
    // How many codes to ask for before giving up on a deposit, when the
    // source keeps returning codes that some parcel already had.
    static constexpr int code_attempts = 3;

    // `layout` lists the compartments' sizes; compartment 1 is layout[0].
    // `hold_time` is how long a code works after deposit. Throws
    // std::invalid_argument for an empty layout or a hold time of zero or less.
    LockerBank(const std::vector<Size>& layout, std::chrono::seconds hold_time, const Clock& clock,
               CodeSource& codes);

    // Not copyable: a copy would be a second bank handing out the same
    // codes for the same doors. Deleting copy also means it is not movable,
    // which keeps the pointers held by the access objects valid.
    LockerBank(const LockerBank&) = delete;
    LockerBank& operator=(const LockerBank&) = delete;

    // Read-only views for screens, tests, and staff.
    [[nodiscard]] const std::vector<Compartment>& compartments() const { return compartments_; }
    // Throws std::out_of_range for a number the bank does not have.
    [[nodiscard]] const Compartment& compartment(CompartmentNumber number) const;
    [[nodiscard]] const Parcel& parcel(ParcelId id) const;  // throws std::out_of_range
    [[nodiscard]] std::size_t free_count(Size size) const;

    // Moves every waiting parcel whose time is up to expired, and returns
    // their ids. The parcels stay in their compartments until a courier
    // collects them. Neither role's operation: the locker's own timer
    // would call this (and collect_expired calls it first).
    std::vector<ParcelId> expire_overdue();

    // [snippet:listeners]
    // Listeners, called in the order they were added. The bank keeps a
    // plain pointer and does not own the listener: whoever adds one keeps
    // it alive, and removes it before destroying it (or destroys the bank
    // first). Adding one already added, or removing one not added, returns
    // false and changes nothing. Both throw std::logic_error if called from
    // inside a listener while events are being sent, because changing the
    // list while the bank walks through it would break the walk.
    bool add_listener(LockerListener& listener);
    bool remove_listener(LockerListener& listener);
    // How many times a listener has thrown. The bank cannot know what a
    // failed listener meant to do, so it counts; a real bank would log it.
    [[nodiscard]] std::size_t listener_failures() const { return listener_failures_; }
    // [/snippet:listeners]

private:
    friend class CourierAccess;   // `friend`: these two classes may use the
    friend class CustomerAccess;  // private functions below; nothing else can

    [[nodiscard]] DepositResult deposit(const ParcelInfo& info);
    [[nodiscard]] PickupResult pick_up(std::string_view code);
    [[nodiscard]] std::vector<Opened> collect_expired();
    [[nodiscard]] bool take_out_of_service(CompartmentNumber number);
    [[nodiscard]] bool return_to_service(CompartmentNumber number);

    [[nodiscard]] Compartment& slot(CompartmentNumber number);
    [[nodiscard]] Parcel& record(ParcelId id);
    [[nodiscard]] Compartment* find_free(Size size);
    [[nodiscard]] Parcel* find_by_code(std::string_view code);

    // [snippet:notify]
    // Sends one event to every listener. `tell` is a function (usually a
    // lambda) that calls the right on_... function on the listener it is
    // given. Every exception is caught here, so this cannot throw, and
    // `noexcept` promises that; an operation that has already changed the
    // bank can then return normally. The depth counter, not a true/false
    // flag, copes with a listener that calls back into the bank and so
    // starts a second round of events inside the first.
    template <typename Tell>
    void notify(const Tell& tell) noexcept {
        ++notify_depth_;
        for (LockerListener* listener : listeners_) {
            try {
                tell(*listener);
            } catch (...) {  // `...` catches anything, not only std::exception
                ++listener_failures_;
            }
        }
        --notify_depth_;
    }
    // [/snippet:notify]

    std::vector<Compartment> compartments_;
    std::vector<Parcel> parcels_;  // every parcel ever deposited; id n is parcels_[n - 1]
    std::chrono::seconds hold_time_;
    const Clock* clock_;  // not owned
    CodeSource* codes_;   // not owned
    std::vector<LockerListener*> listeners_;  // not owned
    std::size_t listener_failures_ = 0;
    int notify_depth_ = 0;  // above 0 while events are being sent
};
// [/snippet:bank]

// [snippet:access]
// The courier's side of the bank. It holds a pointer, not a copy: the bank
// must outlive it.
class CourierAccess {
public:
    explicit CourierAccess(LockerBank& bank) : bank_(&bank) {}

    [[nodiscard]] DepositResult deposit(const ParcelInfo& info) { return bank_->deposit(info); }
    // Opens every compartment holding an expired parcel (expiring any that
    // are due first), marks those parcels returned, and frees the
    // compartments. Returns what was opened, by compartment number.
    [[nodiscard]] std::vector<Opened> collect_expired() { return bank_->collect_expired(); }
    // Close or reopen a door. False, and nothing changes, if the
    // compartment is not free (to close) or not closed (to reopen).
    // Throws std::out_of_range for a number the bank does not have.
    // Really a job for maintenance staff; here the courier side stands in
    // for every staff role.
    [[nodiscard]] bool take_out_of_service(CompartmentNumber number) {
        return bank_->take_out_of_service(number);
    }
    [[nodiscard]] bool return_to_service(CompartmentNumber number) {
        return bank_->return_to_service(number);
    }

private:
    LockerBank* bank_;
};

// The customer's side: one operation, and nothing that opens a door
// without the code.
class CustomerAccess {
public:
    explicit CustomerAccess(LockerBank& bank) : bank_(&bank) {}

    [[nodiscard]] PickupResult pick_up(std::string_view code) { return bank_->pick_up(code); }

private:
    LockerBank* bank_;
};
// [/snippet:access]

}  // namespace locker
