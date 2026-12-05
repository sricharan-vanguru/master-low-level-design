#pragma once

// The courier's price function as it was found, before anyone wrote a
// test for it. Kept unchanged so the steps can be compared with it.

namespace legacy {

extern double g_fuel_surcharge_percent;  // set at startup from the config file

// The price in dollars, or -1 if the parcel cannot be sent.
// service: 0 standard, 1 express, 2 overnight.
double quote(int zone, double kg, int service, bool fragile, bool member);

}  // namespace legacy
