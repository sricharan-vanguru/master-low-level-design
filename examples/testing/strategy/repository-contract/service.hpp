#pragma once

// The drop-off and pick-up feature. It owns the rules' order of events
// and nothing else: storage, time, and codes come through ports, so the
// acceptance criteria can be tested quickly and deterministically.

#include "lockers.hpp"
#include "store.hpp"

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace lockers {

// [snippet:ports]
// The service's only way to learn the time. An interface: apart from the
// destructor, its function is pure virtual (marked `= 0`), so it says what
// a clock can do and leaves how to each class that derives from it. The
// real locker passes SystemClock, and tests pass a clock they move by
// hand. The virtual
// destructor lets an object be destroyed safely through a Clock pointer.
class Clock {
public:
    virtual ~Clock() = default;
    // The current time, in whole minutes. `const`: reading the time does
    // not change the clock.
    [[nodiscard]] virtual Minutes now() const = 0;
};

// Draws pick-up codes. A real one must be unpredictable; see RandomCodes
// in adapters.hpp.
// next() is not const: drawing a code moves the source on (a random
// generator's state, or a test list's position).
class CodeSource {
public:
    virtual ~CodeSource() = default;
    [[nodiscard]] virtual std::string next() = 0;
};
// [/snippet:ports]

// [snippet:service]
// Why a drop-off or a pick-up was turned down. These are expected
// outcomes, not programming errors, so they are returned, not thrown.
enum class Refusal { no_space, unknown_code, expired };
// A readable name for a refusal, such as "no space", for printing.
[[nodiscard]] const char* refusal_name(Refusal refusal) noexcept;

// What a successful pick-up gives back: which door to open.
struct Opened {
    int compartment = 0;
};

// Each result holds exactly one of two things. std::variant is a box that
// holds one value of one of the listed types: a drop-off gives either the
// new Reservation or the Refusal; a pick-up gives either Opened or the
// Refusal. The caller asks which one with std::get_if (see the idiom
// reference on std::variant).
using DropOffResult = std::variant<Reservation, Refusal>;
using PickUpResult = std::variant<Opened, Refusal>;

// The feature itself: it applies the rules in the right order and keeps
// reservations through the store. It owns its copy of the compartment
// list, and only refers to (does not own) the store, clock, and codes.
class DropOffService {
public:
    // The store, clock, and code source must outlive the service.
    // The service keeps references to them (the `&` members below), not
    // copies, so the tests can look into the same store and move the same
    // clock the service uses. The bank is taken by value and moved in.
    DropOffService(std::vector<Compartment> bank, ReservationStore& store, const Clock& clock,
                   CodeSource& codes);

    // AC1, AC2: reserve the best compartment for a parcel, or refuse.
    // Returns the new Reservation (its code, compartment, and deadline)
    // or Refusal::no_space. Throws std::runtime_error if the code source
    // keeps repeating codes in use, and passes on anything the store throws.
    [[nodiscard]] DropOffResult drop_off(Size parcel);
    // AC3, AC4: open the compartment for a valid code, once.
    // Returns Opened, or Refusal::unknown_code or Refusal::expired.
    [[nodiscard]] PickUpResult pick_up(std::string_view code);
    // AC4: free every compartment whose code has expired; returns how many.
    // Until this runs, an expired reservation still holds its compartment,
    // so a scheduled job must call it, for example every few minutes.
    int release_expired();

private:
    // A fresh code that no current reservation uses.
    [[nodiscard]] std::string unused_code();

    std::vector<Compartment> bank_;  // owned: the service's own copy
    ReservationStore& store_;        // not owned: see the constructor comment
    const Clock& clock_;             // not owned, and only read
    CodeSource& codes_;              // not owned
};
// [/snippet:service]

}  // namespace lockers
