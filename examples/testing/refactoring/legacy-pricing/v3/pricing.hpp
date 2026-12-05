#pragma once

// Step 3, tried and then undone in step 4: each service level a class,
// replacing the switch on Service with a virtual call. Everything else
// is as in step 2.

#include <chrono>
#include <optional>

namespace v3 {

enum class Service { standard, express, overnight };

struct Parcel {
    int zone = 1;  // 1 to 4; zone 4 is the islands
    double kg = 0;
    Service service = Service::standard;
    bool fragile = false;
};

// What the price depends on besides the parcel.
struct QuoteTerms {
    std::chrono::weekday pickup_day;
    double fuel_surcharge_percent = 0;
    bool member = false;
};

// The price in dollars, or std::nullopt if the parcel cannot be sent.
std::optional<double> quote(const Parcel& parcel, const QuoteTerms& terms);

// [snippet:service-classes]
// What a service level does to the price of carriage.
// The interface of step 3's "replace conditional with polymorphism": one
// class per case of the old switch, each with its own apply. A caller holds
// a `const ServiceLevel&` and calls apply without knowing which service it
// has; the virtual call runs the version of the actual object.
class ServiceLevel {
public:
    // A virtual destructor, as every base class meant to be used through a
    // pointer or reference should have, so destroying a derived object
    // through the base runs the derived destructor too.
    virtual ~ServiceLevel() = default;
    // The price with this service, or std::nullopt if it does not go to `zone`.
    // `= 0` makes it pure virtual: ServiceLevel has no apply of its own, so
    // it cannot be created by itself, and every concrete class must write one.
    // [[nodiscard]] asks the compiler to warn if a caller ignores the result.
    [[nodiscard]] virtual std::optional<double> apply(double price, int zone) const = 0;
};

// The three cases. `final` says no class may derive from them; `override`
// asks the compiler to check that each apply really replaces the base one.

class StandardService final : public ServiceLevel {
public:
    [[nodiscard]] std::optional<double> apply(double price, int zone) const override;
};

class ExpressService final : public ServiceLevel {
public:
    [[nodiscard]] std::optional<double> apply(double price, int zone) const override;
};

class OvernightService final : public ServiceLevel {
public:
    [[nodiscard]] std::optional<double> apply(double price, int zone) const override;
};

// The one object for each service; it lives as long as the program.
// Returns a reference, not a copy and not an owning pointer: the caller
// only uses the object, and never deletes it.
const ServiceLevel& service_level(Service service);
// [/snippet:service-classes]

// The rules, one function each, in the order quote() applies them.
bool can_carry(double kg);
double carriage(int zone, double kg);
std::optional<double> with_service(double price, Service service, int zone);
double with_handling(double price, bool fragile, std::chrono::weekday pickup_day);
double with_fuel_and_discount(double price, double fuel_surcharge_percent, bool member);
double to_charge(double price);

// The old interface, for callers that have not moved yet.
extern double g_fuel_surcharge_percent;
double quote(int zone, double kg, int service, bool fragile, bool member, int pickup_weekday,
             double fuel_surcharge_percent);
double quote(int zone, double kg, int service, bool fragile, bool member);

}  // namespace v3
