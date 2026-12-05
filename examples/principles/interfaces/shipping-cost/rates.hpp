#pragma once

#include <memory>
#include <optional>

#include "shipping_rate.hpp"

// [snippet:rates]
// Each carrier is one small class. Being abroad is data in the Parcel, not
// another class: each rate decides what it means for its own price.
// `final` means no class may derive from these; `override` asks the
// compiler to check that the function really replaces the interface's
// cost_cents. None of them has data members, so they are tiny and can be
// shared freely.

// Post: 4.50 up to 2 kg, plus 1.50 per started kg above; doubled abroad.
class PostRate final : public ShippingRate {
public:
    [[nodiscard]] std::optional<int> cost_cents(const Parcel& parcel) const override;
};

// Courier: 9.90 up to 10 kg, plus 0.80 per started kg above; plus 12.00 abroad.
class CourierRate final : public ShippingRate {
public:
    [[nodiscard]] std::optional<int> cost_cents(const Parcel& parcel) const override;
};

// Returns 0 at home and an empty optional ("cannot ship") abroad.
class CollectInStore final : public ShippingRate {  // free, but only at home
public:
    [[nodiscard]] std::optional<int> cost_cents(const Parcel& parcel) const override;
};
// [/snippet:rates]

// [snippet:free-above]
// Composition: an offer wraps any other rate instead of subclassing it.
// FreeAbove is a ShippingRate (so it can go anywhere a rate can) and has a
// ShippingRate inside it (the one it makes free). It never names a
// carrier, so it works with PostRate, CourierRate, or a rate written later.
class FreeAbove final : public ShippingRate {
public:
    // Throws std::invalid_argument if `inner` is null or the threshold is negative.
    // `inner` is a std::unique_ptr: the caller hands over ownership, usually
    // as std::make_unique<PostRate>(), and the offer destroys it later.
    FreeAbove(int threshold_cents, std::unique_ptr<const ShippingRate> inner);

    // Not copyable (it owns its inner rate) and not movable: a moved-from
    // offer would hold no rate. Hold offers through std::unique_ptr instead.
    // `= delete` forbids the move operations; declaring them also stops the
    // compiler from writing copy operations, so FreeAbove cannot be copied.
    FreeAbove(FreeAbove&&) = delete;
    FreeAbove& operator=(FreeAbove&&) = delete;

    // Free when the goods reach the threshold, if `inner` can ship at all.
    [[nodiscard]] std::optional<int> cost_cents(const Parcel& parcel) const override;

private:
    int threshold_cents_;  // goods value, in cents, from which delivery is free
    std::unique_ptr<const ShippingRate> inner_;  // owned; never null
};
// [/snippet:free-above]
