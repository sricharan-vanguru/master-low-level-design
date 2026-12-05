#pragma once

// Step 1: the same function, with its two hidden inputs, the day and the
// fuel surcharge, made into parameters. The old signature remains, and
// passes the real day and the global, so no caller changes.

namespace v1 {

extern double g_fuel_surcharge_percent;  // set at startup from the config file

// [snippet:seam]
// The seam: the same price function, but the two inputs it used to fetch
// for itself, the day and the fuel surcharge, are now its last two
// arguments, so a test can choose them.
// The price in dollars, or -1 if the parcel cannot be sent.
// service: 0 standard, 1 express, 2 overnight.
// pickup_weekday: 0 Sunday ... 6 Saturday, as in std::tm. Only 0 and 6 mean
// the weekend; any other number counts as a weekday.
// fuel_surcharge_percent: 12.5 means "add 12.5%".
double quote(int zone, double kg, int service, bool fragile, bool member, int pickup_weekday,
             double fuel_surcharge_percent);

// As before: today's day, and the global surcharge.
// The old five-argument signature, kept so that no caller has to change.
// Two functions with the same name and different parameter lists are
// "overloads": the compiler picks the one whose arguments match the call,
// so every existing five-argument call still compiles and reaches this one.
double quote(int zone, double kg, int service, bool fragile, bool member);
// [/snippet:seam]

}  // namespace v1
