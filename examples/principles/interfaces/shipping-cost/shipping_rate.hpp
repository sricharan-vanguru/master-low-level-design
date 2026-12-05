#pragma once

#include <optional>

#include "parcel.hpp"

// [snippet:interface]
// The variation point: one way of charging for delivery. Code that quotes
// a price depends on this, never on a particular carrier.
// It is an interface: one pure virtual function and no data. Each way of
// shipping is a class derived from it, and callers hold a
// `const ShippingRate&` without knowing which class is behind it.
class ShippingRate {
public:
    // Virtual, so a rate owned through std::unique_ptr<const ShippingRate>
    // is destroyed as its real class (PostRate, FreeAbove, ...).
    virtual ~ShippingRate() = default;

    // The cost in cents, or empty if this rate cannot ship the parcel.
    // `= 0` makes it pure virtual: ShippingRate has no body for it, every
    // concrete rate must provide one (with `override`), and nobody can make
    // a plain ShippingRate object. `const`: asking for a price never
    // changes the rate. The result is std::optional<int>, so "cannot ship"
    // is a separate answer from "costs 0".
    [[nodiscard]] virtual std::optional<int> cost_cents(const Parcel& parcel) const = 0;

protected:
    // Only derived classes may copy or move the base part (no slicing).
    // Slicing is copying only the ShippingRate part of an object: for
    // example, assigning one rate to another through two ShippingRate&
    // references would copy the base part and silently skip the rest. With
    // these protected, code outside the family cannot write such a copy.
    ShippingRate() = default;
    ShippingRate(const ShippingRate&) = default;
    ShippingRate& operator=(const ShippingRate&) = default;
    ShippingRate(ShippingRate&&) = default;
    ShippingRate& operator=(ShippingRate&&) = default;
};
// [/snippet:interface]
