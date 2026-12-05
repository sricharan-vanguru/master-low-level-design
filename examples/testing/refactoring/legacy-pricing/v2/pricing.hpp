#pragma once

// Step 2: the inputs grouped into two parameter objects, the service an
// enum, the "cannot be sent" answer a std::optional, and each rule a
// named function. The old signatures remain, built on the new one.

#include <chrono>
#include <optional>

namespace v2 {

// [snippet:parameter-objects]
// The service as a named type instead of the bare numbers 0, 1, and 2.
// `enum class` keeps the names inside the type (Service::express) and will
// not turn into an int, or be made from one, without a cast, so a day or a
// zone cannot be passed where a service is wanted.
enum class Service { standard, express, overnight };

// A parameter object: what is being sent, grouped in one struct instead of
// four separate arguments. It can be written member by member in braces,
// in declaration order: Parcel{2, 7.5, Service::express, true}. Each member
// has a default (the `= ...`), used for any member the braces leave out.
struct Parcel {
    int zone = 1;  // 1 to 4; zone 4 is the islands
    double kg = 0;
    Service service = Service::standard;
    bool fragile = false;
};

// What the price depends on besides the parcel.
// The second parameter object, for the two inputs that used to be hidden
// (the day and the surcharge) and the membership.
struct QuoteTerms {
    // A day of the week from the standard library, such as
    // std::chrono::Saturday, rather than an int that could mean anything.
    // It has no default written here, so give it one every time.
    std::chrono::weekday pickup_day;
    double fuel_surcharge_percent = 0;
    bool member = false;
};

// The price in dollars, or std::nullopt if the parcel cannot be sent.
// std::optional<double> either holds a price or holds nothing, so "cannot
// be sent" is no longer a price of -1 that a caller might add up by mistake.
// Both arguments are passed by const reference: read, not copied or changed.
std::optional<double> quote(const Parcel& parcel, const QuoteTerms& terms);
// [/snippet:parameter-objects]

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

}  // namespace v2
