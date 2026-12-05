#pragma once

// Step 4: the service classes of step 3 replaced by a table, because the
// services differ only in numbers and one yes-or-no rule. Everything
// else is as in step 2.

#include <chrono>
#include <optional>

namespace v4 {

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

}  // namespace v4
