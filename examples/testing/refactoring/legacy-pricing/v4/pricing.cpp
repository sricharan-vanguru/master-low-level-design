#include "v4/pricing.hpp"

#include <cmath>
#include <ctime>

namespace v4 {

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

// [snippet:service-table]
// Step 4 undoes step 3: the three services differ only in data, a price
// factor and whether they go to the islands, so the rule is a table of
// rows, one per service, and one function that reads it.
namespace {

// One row of the table.
struct ServiceRule {
    Service service;
    double price_factor;
    bool to_the_islands;  // zone 4
};

// The table. `constexpr` means it is fixed when the program is compiled and
// can never change while it runs; `[]` lets the compiler count the rows.
// Each row is written in braces, members in order: service, factor, flag.
constexpr ServiceRule service_rules[] = {
    {Service::standard, 1.0, true},
    {Service::express, 1.5, true},
    {Service::overnight, 2.0, false},
};

}  // namespace

// The same rule as before, read from the table: find the row for the
// service, refuse zone 4 if the row says the service does not go there,
// otherwise multiply by the row's factor. Same prices as steps 2 and 3.
std::optional<double> with_service(double price, Service service, int zone) {
    // Walk the rows, each one by const reference (read, not copied).
    for (const ServiceRule& rule : service_rules) {
        if (rule.service != service) continue;  // not this row: try the next
        // The row is found; one of the next two lines always returns.
        if (zone == 4 && !rule.to_the_islands) return std::nullopt;
        return price * rule.price_factor;
    }
    // A Service with no row would end the loop and get here. All three have
    // rows, so this never happens, but a new service added to the enum and
    // not to the table would be refused here rather than priced.
    return std::nullopt;  // not reached: every Service has a rule
}
// [/snippet:service-table]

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

}  // namespace v4
