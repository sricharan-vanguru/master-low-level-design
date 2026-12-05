#pragma once

// The domain of a parcel locker: compartments, reservations, and the two
// rules the feature depends on. Pure functions, with no storage, clock,
// or randomness, so every rule can be tested with plain values.

#include <chrono>
#include <optional>
#include <ostream>
#include <set>
#include <string>
#include <vector>

namespace lockers {

// [snippet:domain]
// The three compartment sizes. Listed from smallest to largest, so `<`
// compares them by size: Size::small < Size::medium < Size::large. A parcel
// fits in a compartment of its own size or any larger one.
enum class Size { small, medium, large };  // ordered: each fits in the next

// One door in the locker bank: its number (printed on the door) and size.
// Plain data: `{2, Size::medium}` builds one, members in order; `{}` uses the defaults.
struct Compartment {
    int number = 0;
    Size size = Size::small;
};

// Minutes since a fixed starting point (in the real locker, the system
// clock's epoch). Whole minutes are all the
// rules need, and they keep stored reservations simple.
// `using` gives std::chrono::minutes a shorter name. It is still a type
// that knows its unit: 72 hours converts to it automatically, but a bare
// int must be wrapped, as in Minutes(600) or 600min, to become one.
using Minutes = std::chrono::minutes;

// A code reserved for one compartment until a deadline.
// code: what the customer types; compartment: the door number it opens;
// expires: the minute at which the code stops working (an absolute time,
// not a duration). `expires{}` starts it at zero minutes.
struct Reservation {
    std::string code;
    int compartment = 0;
    Minutes expires{};

    // `= default` asks the compiler to write ==, comparing the three
    // members in order. Tests use it to check a whole reservation at once.
    friend bool operator==(const Reservation&, const Reservation&) = default;
};

// AC4: a code works for 72 hours after the drop-off.
// std::chrono::hours(72) converts to Minutes exactly: 4320 minutes.
// `inline constexpr` makes one compile-time constant that every file
// including this header can share.
inline constexpr Minutes hold_time = std::chrono::hours(72);

// AC1: the smallest free compartment the parcel fits in, and among those
// the lowest number; nullopt if none is free.
// bank: every compartment; occupied: the numbers already reserved;
// parcel: the size to fit. Returns a compartment number, or an empty
// std::optional when nothing free is big enough. Reads its inputs only:
// it changes nothing, so the same inputs always give the same answer.
[[nodiscard]] std::optional<int> choose_compartment(const std::vector<Compartment>& bank,
                                                    const std::set<int>& occupied,
                                                    Size parcel);

// AC4: a reservation stops working at its deadline, not a minute later.
// `>=` is the whole rule: at exactly `expires` the code is already
// expired. Writing `>` instead would let the code work one minute too
// long. noexcept: comparing two durations cannot throw.
[[nodiscard]] constexpr bool is_expired(const Reservation& r, Minutes now) noexcept {
    return now >= r.expires;
}
// [/snippet:domain]

[[nodiscard]] const char* size_name(Size size) noexcept;
std::ostream& operator<<(std::ostream& out, const Reservation& r);

}  // namespace lockers
