#include "v3/pricing.hpp"

#include <cmath>
#include <ctime>

namespace v3 {

double g_fuel_surcharge_percent = 0;

namespace {

struct ZoneRate {
    double first_kg;
    double each_extra_kg;
};

// Any zone but 1 to 3 is charged as zone 4, as it always has been.
ZoneRate zone_rate(int zone) {
    switch (zone) {
        case 1: return {4.50, 1.10};
        case 2: return {6.00, 1.10};
        case 3: return {8.25, 1.75};
        default: return {12.00, 1.75};
    }
}

}  // namespace

// The old check, negated as a whole. A NaN weight fails every comparison,
// so the old code let it through, and so does this, until step 5.
bool can_carry(double kg) { return !(kg <= 0 || kg > 30); }

double carriage(int zone, double kg) {
    const ZoneRate rate = zone_rate(zone);
    double price = rate.first_kg;
    if (kg > 1) price += (std::ceil(kg) - 1) * rate.each_extra_kg;  // each started kg after the first
    return price;
}

// [snippet:service-impl]
// The three apply functions: the three cases of the old switch, each now in
// its own class. `int /*zone*/` leaves the parameter unnamed, because
// standard and express do not need the zone; the comment says what it is.
std::optional<double> StandardService::apply(double price, int /*zone*/) const { return price; }

std::optional<double> ExpressService::apply(double price, int /*zone*/) const {
    return price * 1.5;
}

std::optional<double> OvernightService::apply(double price, int zone) const {
    if (zone == 4) return std::nullopt;  // no overnight service to the islands
    return price * 2;
}

// Turns the enum into the matching object. Each `static` local is created
// once, the first time this function runs, and then lives until the program
// ends, so returning a reference to it is safe: it never dangles. Since
// C++11 that first creation is safe even if two threads call this at once.
// Note that a switch is still needed here, to go from enum to object.
const ServiceLevel& service_level(Service service) {
    static const StandardService standard;
    static const ExpressService express;
    static const OvernightService overnight;
    switch (service) {
        case Service::standard: return standard;
        case Service::express: return express;
        case Service::overnight: return overnight;
    }
    return standard;  // not reached: every Service is handled above
}

// The same rule as step 2's with_service: find the object for the
// service, then make the virtual call, which runs that object's apply.
std::optional<double> with_service(double price, Service service, int zone) {
    return service_level(service).apply(price, zone);
}
// [/snippet:service-impl]

double with_handling(double price, bool fragile, std::chrono::weekday pickup_day) {
    if (fragile) price += 3.00;
    if (pickup_day == std::chrono::Saturday || pickup_day == std::chrono::Sunday) {
        price += 2.00;  // weekend collection
    }
    return price;
}

double with_fuel_and_discount(double price, double fuel_surcharge_percent, bool member) {
    price = price * (1 + fuel_surcharge_percent / 100);
    if (member) price = price * 0.9;
    return price;
}

double to_charge(double price) {
    if (price < 5.00) price = 5.00;  // the minimum charge, after any discount
    return std::round(price * 100) / 100;
}

std::optional<double> quote(const Parcel& parcel, const QuoteTerms& terms) {
    if (!can_carry(parcel.kg)) return std::nullopt;
    const std::optional<double> carried =
        with_service(carriage(parcel.zone, parcel.kg), parcel.service, parcel.zone);
    if (!carried) return std::nullopt;
    const double handled = with_handling(*carried, parcel.fragile, terms.pickup_day);
    return to_charge(with_fuel_and_discount(handled, terms.fuel_surcharge_percent, terms.member));
}

namespace {

// The old code treated every number but 1 and 2 as standard.
Service to_service(int service) {
    if (service == 1) return Service::express;
    if (service == 2) return Service::overnight;
    return Service::standard;
}

}  // namespace

double quote(int zone, double kg, int service, bool fragile, bool member, int pickup_weekday,
             double fuel_surcharge_percent) {
    const Parcel parcel{zone, kg, to_service(service), fragile};
    const QuoteTerms terms{std::chrono::weekday(static_cast<unsigned>(pickup_weekday)),
                           fuel_surcharge_percent, member};
    return quote(parcel, terms).value_or(-1);
}

double quote(int zone, double kg, int service, bool fragile, bool member) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return quote(zone, kg, service, fragile, member, local->tm_wday, g_fuel_surcharge_percent);
}

}  // namespace v3
