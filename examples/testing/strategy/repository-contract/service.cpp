#include "service.hpp"

#include <set>
#include <stdexcept>
#include <utility>

namespace lockers {

const char* refusal_name(Refusal refusal) noexcept {
    switch (refusal) {
        case Refusal::no_space: return "no space";
        case Refusal::unknown_code: return "unknown code";
        case Refusal::expired: return "expired";
    }
    return "unknown";
}

DropOffService::DropOffService(std::vector<Compartment> bank, ReservationStore& store,
                               const Clock& clock, CodeSource& codes)
    : bank_(std::move(bank)), store_(store), clock_(clock), codes_(codes) {}

// [snippet:service-impl]
// AC1 and AC2. Works out which compartments are taken, asks the rule for
// the best free one, and only then draws a code and stores the
// reservation. A refusal changes nothing.
DropOffResult DropOffService::drop_off(Size parcel) {
    // The store does not keep a list of occupied compartments, so build
    // one: every current reservation holds its compartment, expired or not.
    std::set<int> occupied;
    for (const Reservation& r : store_.all()) occupied.insert(r.compartment);
    const std::optional<int> compartment = choose_compartment(bank_, occupied, parcel);
    // An empty optional is false: no compartment fits. Returning a Refusal
    // where a DropOffResult is expected puts the Refusal in the variant.
    if (!compartment) return Refusal::no_space;

    // *compartment reads the number out of the optional (safe: it was just
    // checked). The deadline is the current time plus 72 hours. The three
    // values inside the braces are worked out left to right, so the code
    // is drawn first. If unused_code() throws, nothing has been stored.
    Reservation reservation{unused_code(), *compartment, clock_.now() + hold_time};
    store_.add(reservation);  // the store keeps its own copy
    return reservation;  // the caller gets the code to give to the customer
}

// AC3 and AC4. Finds the code, refuses it if it is unknown or expired,
// and otherwise removes the reservation so the code cannot be used again.
PickUpResult DropOffService::pick_up(std::string_view code) {
    // find() returns a copy of the reservation, or an empty optional.
    const std::optional<Reservation> found = store_.find(code);
    if (!found) return Refusal::unknown_code;
    // An expired code is refused but not removed here: its compartment is
    // freed later by release_expired().
    if (is_expired(*found, clock_.now())) return Refusal::expired;
    store_.remove(code);  // a code opens its compartment once
    // `found` is a copy, so it is still readable after the removal.
    return Opened{found->compartment};
}

// AC4. Removes every expired reservation and counts how many went.
int DropOffService::release_expired() {
    int released = 0;
    // store_.all() returns a vector by value, so the loop walks a copy.
    // Removing reservations from the store inside the loop is therefore
    // safe: it does not disturb the list being walked.
    for (const Reservation& r : store_.all()) {
        // `&&` stops early: remove() runs only for an expired reservation,
        // and the count goes up only if remove() really found and removed it.
        if (is_expired(r, clock_.now()) && store_.remove(r.code)) ++released;
    }
    return released;
}

// Codes are random, so two may collide; a code in use is never handed
// out twice. Five collisions in a row means the source is broken.
// Each attempt draws a code and keeps it only if no reservation has it.
// Five draws, all in use, end in std::runtime_error instead of looping
// forever.
std::string DropOffService::unused_code() {
    for (int attempt = 0; attempt < 5; ++attempt) {
        std::string code = codes_.next();
        if (!store_.find(code)) return code;  // nobody has it: use it
    }
    throw std::runtime_error("the code source keeps repeating codes in use");
}
// [/snippet:service-impl]

}  // namespace lockers
