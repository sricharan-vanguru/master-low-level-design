#pragma once

#include <optional>
#include <stdexcept>
#include <string_view>

#include "types.hpp"

namespace locker {

// [snippet:compartment]
// The life of one compartment:
//   free -> occupied        a courier puts a parcel in
//   occupied -> free        the customer takes it, or a courier collects it
//   free -> out_of_service  staff close a broken door
//   out_of_service -> free  staff reopen it
// Nothing else. In particular an occupied compartment cannot go out of
// service: the parcel inside must come out first, or it would be stuck.
enum class CompartmentState { free, occupied, out_of_service };

[[nodiscard]] constexpr std::string_view to_string(CompartmentState state) {
    switch (state) {
        case CompartmentState::free: return "free";
        case CompartmentState::occupied: return "occupied";
        case CompartmentState::out_of_service: return "out of service";
    }
    return "?";
}

// True if the table above allows a move from `from` to `to`.
[[nodiscard]] constexpr bool can_move(CompartmentState from, CompartmentState to) {
    switch (from) {
        case CompartmentState::free:
            return to == CompartmentState::occupied || to == CompartmentState::out_of_service;
        case CompartmentState::occupied:
        case CompartmentState::out_of_service:
            return to == CompartmentState::free;
    }
    return false;
}

// One door in the bank: its number, its size, its state, and the parcel
// inside if there is one. A value type: the bank keeps its compartments
// by value in a vector. The rule it keeps (its invariant): it holds a
// parcel id exactly when it is occupied.
class Compartment {
public:
    Compartment(CompartmentNumber number, Size size) : number_(number), size_(size) {}

    [[nodiscard]] CompartmentNumber number() const { return number_; }
    [[nodiscard]] Size size() const { return size_; }
    [[nodiscard]] CompartmentState state() const { return state_; }
    // The parcel inside, or std::nullopt (no value) when not occupied.
    [[nodiscard]] std::optional<ParcelId> parcel() const { return parcel_; }

    // Each of these makes one move from the table, and only from the state
    // named. Anything else throws std::logic_error and changes nothing. The
    // bank checks the state first, so in the bank a throw would be a bug.
    void occupy(ParcelId parcel) {
        move(CompartmentState::free, CompartmentState::occupied);
        parcel_ = parcel;
    }
    void release() {
        move(CompartmentState::occupied, CompartmentState::free);
        parcel_.reset();  // empty again
    }
    void take_out_of_service() { move(CompartmentState::free, CompartmentState::out_of_service); }
    void return_to_service() { move(CompartmentState::out_of_service, CompartmentState::free); }

private:
    // The one place the state changes. Checking `from` as well as the
    // table matters: occupied -> free and out_of_service -> free are both
    // legal, but release() must not reopen a closed door.
    void move(CompartmentState from, CompartmentState to) {
        if (state_ != from || !can_move(from, to)) throw std::logic_error("illegal compartment move");
        state_ = to;
    }

    CompartmentNumber number_;
    Size size_;
    CompartmentState state_ = CompartmentState::free;
    std::optional<ParcelId> parcel_;
};
// [/snippet:compartment]

}  // namespace locker
