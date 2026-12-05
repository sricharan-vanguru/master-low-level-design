#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace locker {

// [snippet:types]
// The three sizes, smallest first. A parcel of one size fits a compartment
// of that size or any larger one; `enum class` values can be compared with
// < and >, and they compare in the order they are declared here.
enum class Size { small, medium, large };

[[nodiscard]] constexpr std::string_view to_string(Size size) {
    switch (size) {
        case Size::small: return "small";
        case Size::medium: return "medium";
        case Size::large: return "large";
    }
    return "?";  // not reached: every value is handled above
}

// Every size, smallest first, for loops that try one size after another.
inline constexpr Size all_sizes[] = {Size::small, Size::medium, Size::large};

// Compartments are numbered 1, 2, 3, ... in the order the bank was built
// with. The number is printed on the door, so it starts at 1, not 0.
using CompartmentNumber = std::size_t;

// A parcel's id. A struct around the number, rather than a bare number,
// so that a parcel id cannot be passed where a compartment number is
// expected by mistake: the compiler refuses it. `= default` on == compares
// the one member.
struct ParcelId {
    std::size_t value = 0;
    friend bool operator==(ParcelId, ParcelId) = default;
};

// What a courier hands over: who the parcel is for, and how big it is.
struct ParcelInfo {
    std::string recipient;  // a phone number or account id, used to send the code
    Size size = Size::small;
};
// [/snippet:types]

}  // namespace locker
