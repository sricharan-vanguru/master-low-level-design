#include "lockers.hpp"

namespace lockers {

// [snippet:choose]
// Looks at every compartment once and keeps the best candidate seen so
// far. "Best" means: big enough and free, then the smallest size, then
// the lowest number. It does not rely on the order of `bank`.
std::optional<int> choose_compartment(const std::vector<Compartment>& bank,
                                      const std::set<int>& occupied, Size parcel) {
    // A pointer to the best compartment so far, or nullptr while there is
    // none yet. It points into `bank`, which outlives this function call,
    // so it stays valid; the function returns a copy of the number, never
    // the pointer.
    const Compartment* best = nullptr;
    for (const Compartment& c : bank) {
        // Skip what cannot be used: too small for the parcel, or already
        // reserved. contains() asks the set "is this number in you?".
        if (c.size < parcel || occupied.contains(c.number)) continue;
        // Take this one if it is the first usable compartment, or smaller
        // than the best so far, or the same size with a lower number.
        // `best == nullptr` is tested first, so best->size is read only
        // when best points at something.
        if (best == nullptr || c.size < best->size ||
            (c.size == best->size && c.number < best->number)) {
            best = &c;  // & takes the address of the element in the bank
        }
    }
    if (best == nullptr) return std::nullopt;  // nothing free is big enough
    return best->number;  // an int converts to std::optional<int> holding it
}
// [/snippet:choose]

const char* size_name(Size size) noexcept {
    switch (size) {
        case Size::small: return "small";
        case Size::medium: return "medium";
        case Size::large: return "large";
    }
    return "unknown";
}

std::ostream& operator<<(std::ostream& out, const Reservation& r) {
    return out << "{" << r.code << ", compartment " << r.compartment << ", expires "
               << r.expires.count() << "}";
}

}  // namespace lockers
