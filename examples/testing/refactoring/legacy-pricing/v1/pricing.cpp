#include "v1/pricing.hpp"

#include <cmath>
#include <ctime>

namespace v1 {

double g_fuel_surcharge_percent = 0;

// [snippet:seam-impl]
// The body of the legacy function, copied without a single change except
// where it read the two hidden inputs; each of those places is marked
// "Step 1" below. Every rule, every odd case (NaN weights, zones 0 and 5,
// unknown service numbers), and the order of the rules stay as they were.
double quote(int zone, double kg, int service, bool fragile, bool member, int pickup_weekday,
             double fuel_surcharge_percent) {
    if (kg <= 0 || kg > 30) return -1;
    double price;
    double per_kg;
    if (zone == 1) {
        price = 4.50;
        per_kg = 1.10;
    } else if (zone == 2) {
        price = 6.00;
        per_kg = 1.10;
    } else if (zone == 3) {
        price = 8.25;
        per_kg = 1.75;
    } else {
        price = 12.00;
        per_kg = 1.75;
    }
    if (kg > 1) price += (std::ceil(kg) - 1) * per_kg;  // each started kg after the first
    if (service == 1) {
        price *= 1.5;
    } else if (service == 2) {
        if (zone == 4) return -1;  // no overnight service to the islands
        price *= 2;
    }
    if (fragile) price += 3.00;
    // Step 1: the day is the argument, not the clock. The clock and the
    // std::localtime call moved, unchanged, into the old signature below.
    if (pickup_weekday == 0 || pickup_weekday == 6) price += 2.00;  // weekend collection
    // Step 1: the surcharge is the argument, not the global.
    price = price * (1 + fuel_surcharge_percent / 100);
    if (member) price = price * 0.9;
    if (price < 5.00) price = 5.00;
    return std::round(price * 100) / 100;
}

// The old signature. It does exactly what the old body did to find the two
// hidden inputs, reads the clock and the global, and hands them to the
// seven-argument version, so a caller gets the same price as before.
double quote(int zone, double kg, int service, bool fragile, bool member) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return quote(zone, kg, service, fragile, member, local->tm_wday, g_fuel_surcharge_percent);
}
// [/snippet:seam-impl]

}  // namespace v1
