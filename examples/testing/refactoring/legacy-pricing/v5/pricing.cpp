#include "v5/pricing.hpp"

#include <cmath>
#include <ctime>

namespace v5 {

double g_fuel_surcharge_percent = 0;

namespace {

struct ZoneRate {
    double first_kg;
    double each_extra_kg;
};

// Only for zones 1 to 4: quote() refuses the rest first.
ZoneRate zone_rate(int zone) {
    switch (zone) {
        case 1: return {4.50, 1.10};
        case 2: return {6.00, 1.10};
        case 3: return {8.25, 1.75};
        default: return {12.00, 1.75};
    }
}

}  // namespace

// [snippet:nan-fix]
// Changed in step 5: a NaN weight fails both comparisons, so it is refused.
// This is the "tidier" form that changed prices when it was tried as a
// refactoring in step 2. Here the change is wanted: it is a bug fix, made in
// its own step and checked against its own recording. For every ordinary
// number it gives the same answer as `!(kg <= 0 || kg > 30)`; only for a
// NaN do they differ (this returns false, the old form true).
bool can_carry(double kg) { return kg > 0 && kg <= 30; }
// [/snippet:nan-fix]

double carriage(int zone, double kg) {
    const ZoneRate rate = zone_rate(zone);
    double price = rate.first_kg;
    if (kg > 1) price += (std::ceil(kg) - 1) * rate.each_extra_kg;  // each started kg after the first
    return price;
}

namespace {

struct ServiceRule {
    Service service;
    double price_factor;
    bool to_the_islands;  // zone 4
};

constexpr ServiceRule service_rules[] = {
    {Service::standard, 1.0, true},
    {Service::express, 1.5, true},
    {Service::overnight, 2.0, false},
};

}  // namespace

std::optional<double> with_service(double price, Service service, int zone) {
    for (const ServiceRule& rule : service_rules) {
        if (rule.service != service) continue;
        if (zone == 4 && !rule.to_the_islands) return std::nullopt;
        return price * rule.price_factor;
    }
    return std::nullopt;  // not reached: every Service has a rule
}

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

// [snippet:zone-fix]
// New in step 5: true only for the four zones that exist, 1 to 4.
bool is_zone(int zone) { return zone >= 1 && zone <= 4; }

// The same as step 4's quote, with one change on the first line: a zone that
// does not exist, such as 0 or 5, is now refused instead of being priced as
// zone 4. Everything after that line is as before. (can_carry, on the same
// line, also changed in step 5, to refuse a NaN weight.)
std::optional<double> quote(const Parcel& parcel, const QuoteTerms& terms) {
    // Refuse the parcel if the zone is unknown OR the weight cannot be
    // carried; || stops at the first true part, so a bad zone is enough.
    if (!is_zone(parcel.zone) || !can_carry(parcel.kg)) return std::nullopt;
    const std::optional<double> carried =
        with_service(carriage(parcel.zone, parcel.kg), parcel.service, parcel.zone);
    if (!carried) return std::nullopt;
    const double handled = with_handling(*carried, parcel.fragile, terms.pickup_day);
    return to_charge(with_fuel_and_discount(handled, terms.fuel_surcharge_percent, terms.member));
}
// [/snippet:zone-fix]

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

}  // namespace v5
