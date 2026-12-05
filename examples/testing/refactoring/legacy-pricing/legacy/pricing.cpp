#include "legacy/pricing.hpp"

#include <cmath>
#include <ctime>

namespace legacy {

double g_fuel_surcharge_percent = 0;

// [snippet:legacy]
// The courier's price for one parcel, as the code was found. This is the
// code BEFORE any refactoring: the comments say what it does and where it is
// hard to test or change; the code itself is left exactly as it was.
//
// Inputs: the zone (1 to 4, where 4 is the islands), the weight in kg, the
// service as a bare number (0 standard, 1 express, 2 overnight), and two
// yes/no flags. Result: the price in dollars, rounded to the cent, or -1
// for "cannot be sent". There is no exception and no separate error type:
// a caller must remember to compare the result with -1.
//
// Two more inputs are hidden inside the body, where no caller can see or
// set them: today's day of the week, read from the system clock, and the
// fuel surcharge, read from a global variable. Those two make it hard to
// test, because a test cannot choose them.
//
// The rules run in a fixed order, top to bottom, and the order changes the
// answer: weight, zone rate, extra kilograms, service, handling, fuel,
// discount, minimum charge, rounding.
double quote(int zone, double kg, int service, bool fragile, bool member) {
    // Refuse a weight of 0 or less, or over 30. Note what this lets through:
    // a NaN ("not a number") weight makes every comparison false, so it is
    // NOT refused here, and goes on to be priced.
    if (kg <= 0 || kg > 30) return -1;
    // Declared with no value; each branch of the if/else chain below gives
    // both a value, so neither is read before it is set.
    double price;
    double per_kg;
    // The zone rates: the price of the first kilogram and of each kilogram
    // after it.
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
        // Every other zone number lands here, not only 4: zones 0, 5, or -7
        // that do not exist are quietly priced as the islands.
        price = 12.00;
        per_kg = 1.75;
    }
    // std::ceil rounds up to a whole number, so 1.01 kg counts as 2 and
    // 7.5 kg as 8. Minus the first kilogram, that is 1 and 7 extra kilograms.
    if (kg > 1) price += (std::ceil(kg) - 1) * per_kg;  // each started kg after the first
    // The service is a bare number: 1 and 2 are checked, and every other
    // number, including ones nobody meant such as 3 or -1, is standard.
    if (service == 1) {
        price *= 1.5;
    } else if (service == 2) {
        // Only zone 4 is refused. Zones 0 and 5 were priced as zone 4 above,
        // but get overnight service here, because this check names 4 alone.
        if (zone == 4) return -1;  // no overnight service to the islands
        price *= 2;
    }
    if (fragile) price += 3.00;
    // Hidden input 1, the day. std::time(nullptr) reads the current time from
    // the system clock; std::localtime turns it into a local calendar date, a
    // std::tm, whose tm_wday is the day of the week, 0 Sunday to 6 Saturday.
    // A test cannot choose this day, so the same test can pass on a Tuesday
    // and fail on a Saturday. (std::localtime returns a pointer to one
    // object shared inside the C library, which the next call overwrites,
    // and a null pointer if it fails; this code does not check for that.)
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local->tm_wday == 0 || local->tm_wday == 6) price += 2.00;  // weekend collection
    // Hidden input 2, the fuel surcharge: a global, set at startup. A test
    // can assign it, but every test then shares it. 12.5 means "add 12.5%",
    // so the price is multiplied by 1.125.
    price = price * (1 + g_fuel_surcharge_percent / 100);
    if (member) price = price * 0.9;  // 10% off, after the fuel surcharge
    // The minimum comes after the discount, so a member's 4.05 becomes 5.00.
    if (price < 5.00) price = 5.00;
    // Round to the cent: times 100, round to the nearest whole number (a
    // half rounds away from zero), divide by 100. The answer is still a
    // double, so it is the closest double to the cent value, such as 25.87.
    return std::round(price * 100) / 100;
}
// [/snippet:legacy]

}  // namespace legacy
