#include "v2/pricing.hpp"

#include <cmath>
#include <ctime>

namespace v2 {

double g_fuel_surcharge_percent = 0;

// [snippet:rules]
// Each rule of the old body, pulled out into a function of its own with a
// name (the "extract function" refactoring), in the order the old body ran
// them. Every rule computes exactly what the old lines did, odd cases
// included; quote() at the end calls them in that order.

// namespace { ... } with no name: what is inside is private to this file.
namespace {

// The two prices that make up a zone's rate, given names instead of the
// two loose variables the old code set in each branch.
struct ZoneRate {
    double first_kg;
    double each_extra_kg;
};

// Any zone but 1 to 3 is charged as zone 4, as it always has been.
// `return {4.50, 1.10};` builds a ZoneRate from its two members, in order.
ZoneRate zone_rate(int zone) {
    switch (zone) {
        case 1: return {4.50, 1.10};
        case 2: return {6.00, 1.10};
        case 3: return {8.25, 1.75};
        default: return {12.00, 1.75};  // zone 4, and also 0, 5, -7, ...
    }
}

}  // namespace

// The old check, negated as a whole. A NaN weight fails every comparison,
// so the old code let it through, and so does this, until step 5.
// True if the parcel's weight can be accepted. The ! ("not") is applied to
// the old refusal condition as a whole, so this is true exactly when the
// old code did not return -1 for the weight, NaN included.
bool can_carry(double kg) { return !(kg <= 0 || kg > 30); }

// The price of carrying the parcel to its zone, before any service,
// handling, fuel, or discount: the first kilogram, plus each started
// kilogram after it. A NaN weight makes `kg > 1` false, so it pays the
// first kilogram only.
double carriage(int zone, double kg) {
    const ZoneRate rate = zone_rate(zone);
    double price = rate.first_kg;
    if (kg > 1) price += (std::ceil(kg) - 1) * rate.each_extra_kg;  // each started kg after the first
    return price;
}

// The price with the service applied, or std::nullopt if that service does
// not go to `zone`. Returning a plain double, as in `return price;`, puts it
// into the optional, which then holds a price.
std::optional<double> with_service(double price, Service service, int zone) {
    switch (service) {
        case Service::standard: return price;
        case Service::express: return price * 1.5;
        case Service::overnight:
            if (zone == 4) return std::nullopt;  // no overnight service to the islands
            return price * 2;
    }
    // Compilers warn if a function could reach its end without a return, and
    // cannot be sure that `service` holds one of the three names (a cast
    // could put another number in it), so this line is there for them.
    return std::nullopt;  // not reached: every Service is handled above
}

// The two handling surcharges: 3.00 for a fragile parcel, 2.00 for
// collection on a Saturday or a Sunday. `price` is a copy of the caller's
// value (passed by value), so changing it here changes nothing outside.
double with_handling(double price, bool fragile, std::chrono::weekday pickup_day) {
    if (fragile) price += 3.00;
    if (pickup_day == std::chrono::Saturday || pickup_day == std::chrono::Sunday) {
        price += 2.00;  // weekend collection
    }
    return price;
}

// The fuel surcharge first, then the member's 10% off, as two separate
// multiplications in that order. The page shows why merging them into one
// factor would change some prices by a cent.
double with_fuel_and_discount(double price, double fuel_surcharge_percent, bool member) {
    price = price * (1 + fuel_surcharge_percent / 100);
    if (member) price = price * 0.9;
    return price;
}

// The amount actually charged: at least 5.00, rounded to the cent.
double to_charge(double price) {
    if (price < 5.00) price = 5.00;  // the minimum charge, after any discount
    return std::round(price * 100) / 100;
}

// The whole price, built from the rules in the old order. Each step hands
// its result to the next. Two steps can refuse the parcel, and each refusal
// returns std::nullopt at once, so nothing after it runs.
std::optional<double> quote(const Parcel& parcel, const QuoteTerms& terms) {
    if (!can_carry(parcel.kg)) return std::nullopt;  // refusal 1: the weight
    // The inner call runs first: carriage for the zone and weight, then the
    // service applied to that price.
    const std::optional<double> carried =
        with_service(carriage(parcel.zone, parcel.kg), parcel.service, parcel.zone);
    // An empty optional converts to false: refusal 2, overnight to zone 4.
    if (!carried) return std::nullopt;
    // *carried takes the price out of the optional; it is safe here because
    // the line above has just made sure the optional holds one.
    const double handled = with_handling(*carried, parcel.fragile, terms.pickup_day);
    // Fuel and discount, then the minimum and rounding. The double that
    // to_charge returns is turned into an optional holding that price.
    return to_charge(with_fuel_and_discount(handled, terms.fuel_surcharge_percent, terms.member));
}
// [/snippet:rules]

// [snippet:old-interface]
namespace {

// The old code treated every number but 1 and 2 as standard.
// Turns the old service number into the enum, keeping that behaviour: 3 or
// -1 still become Service::standard, so the prices stay the same.
Service to_service(int service) {
    if (service == 1) return Service::express;
    if (service == 2) return Service::overnight;
    return Service::standard;
}

}  // namespace

// Step 1's seven-argument seam, now a thin adapter: it converts the old
// bare arguments into the two parameter objects, calls the new quote, and
// converts the answer back to the old form. The golden master calls this
// one for every version, so every version is compared in the same way.
double quote(int zone, double kg, int service, bool fragile, bool member, int pickup_weekday,
             double fuel_surcharge_percent) {
    // Braces fill the members in the order they are declared in Parcel.
    const Parcel parcel{zone, kg, to_service(service), fragile};
    // std::chrono::weekday is made from an unsigned number, so the int is
    // converted first with static_cast. 0 is Sunday and 6 Saturday, as in
    // tm_wday; but 7 also means Sunday here, where step 1 saw a weekday
    // (the page explains why that is safe for the real callers).
    const QuoteTerms terms{std::chrono::weekday(static_cast<unsigned>(pickup_weekday)),
                           fuel_surcharge_percent, member};
    // value_or(-1): the price if the optional holds one, otherwise -1, the
    // old "cannot be sent" answer.
    return quote(parcel, terms).value_or(-1);
}
// [/snippet:old-interface]

double quote(int zone, double kg, int service, bool fragile, bool member) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return quote(zone, kg, service, fragile, member, local->tm_wday, g_fuel_surcharge_percent);
}

}  // namespace v2
