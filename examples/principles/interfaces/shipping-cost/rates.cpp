#include "rates.hpp"

#include <stdexcept>
#include <utility>

// [snippet:rates-impl]
// The same tariffs as the old subclasses, now reading only the Parcel.
// started_kg_above(grams, limit) counts whole or part kilograms above the
// limit: 2300 g is 1 kg above 2000 g. Returning a plain int from a function
// whose result type is std::optional<int> fills the optional with it.
std::optional<int> PostRate::cost_cents(const Parcel& parcel) const {
    const int home = 450 + 150 * started_kg_above(parcel.weight_grams, 2000);
    // `?:` reads "if abroad, twice the home price, otherwise the home price".
    return parcel.abroad ? 2 * home : home;
}

std::optional<int> CourierRate::cost_cents(const Parcel& parcel) const {
    const int home = 990 + 80 * started_kg_above(parcel.weight_grams, 10000);
    return parcel.abroad ? home + 1200 : home;
}

// The rate that showed the interface needed std::optional: abroad it cannot
// ship at all, which is different from shipping for free.
std::optional<int> CollectInStore::cost_cents(const Parcel& parcel) const {
    if (parcel.abroad) return std::nullopt;  // an empty optional: not available
    return 0;
}
// [/snippet:rates-impl]

// [snippet:free-above-impl]
// std::move(inner) passes ownership of the wrapped rate from the parameter
// to the member inner_; a unique_ptr cannot be copied, only moved. The
// checks then look at the members. If one throws, the half-built offer is
// destroyed and inner_ deletes the wrapped rate, so nothing leaks.
FreeAbove::FreeAbove(int threshold_cents, std::unique_ptr<const ShippingRate> inner)
    : threshold_cents_{threshold_cents}, inner_{std::move(inner)} {
    if (!inner_) throw std::invalid_argument("FreeAbove needs a rate to wrap");
    if (threshold_cents_ < 0) throw std::invalid_argument("threshold must not be negative");
}

// Asks the wrapped rate first, then decides whether to waive the price.
std::optional<int> FreeAbove::cost_cents(const Parcel& parcel) const {
    // A virtual call through the interface: runs PostRate's, CourierRate's,
    // or any other rate's cost_cents, whichever inner_ really points to.
    const std::optional<int> normal = inner_->cost_cents(parcel);
    if (!normal) return std::nullopt;  // an offer cannot make a rate available
    // *normal reads the int inside the optional; safe, as it is not empty.
    // At or above the threshold the delivery is free, otherwise full price.
    return parcel.goods_cents >= threshold_cents_ ? 0 : *normal;
}
// [/snippet:free-above-impl]
