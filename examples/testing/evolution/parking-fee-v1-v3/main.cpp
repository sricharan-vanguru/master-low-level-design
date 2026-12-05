// Prices four stays with every version, to show what each change changed.
#include "start/fee.hpp"
#include "v1/fee.hpp"
#include "v2/fee.hpp"
#include "v3/fee.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>

using namespace std::chrono;

namespace {

local_time<minutes> at(minutes time_of_day) {
    return local_days{2026y / March / 13} + time_of_day;
}

void print(const char* label, std::int64_t cents) {
    std::printf("  %-26s %3lld.%02lld\n", label, static_cast<long long>(cents / 100),
                static_cast<long long>(cents % 100));
}

}  // namespace

int main() {
    struct Example {
        const char* label;
        local_time<minutes> entry;
        local_time<minutes> exit;
        bool motorcycle;
    };
    const Example examples[] = {
        {"Car, 12:00 to 14:00", at(12h), at(14h), false},
        {"Motorcycle, 12:00 to 14:00", at(12h), at(14h), true},
        {"Car, 20:00 to 10:00 next day", at(20h), at(24h + 10h), false},
        {"Car, 06:30 to 08:00", at(6h + 30min), at(8h), false},
    };
    for (const Example& e : examples) {
        std::printf("%s\n", e.label);
        const auto v1_vehicle = e.motorcycle ? v1::Vehicle::motorcycle : v1::Vehicle::car;
        const auto v2_vehicle = e.motorcycle ? v2::Vehicle::motorcycle : v2::Vehicle::car;
        const auto v3_vehicle = e.motorcycle ? v3::Vehicle::motorcycle : v3::Vehicle::car;
        print("start (no vehicles)", start::parking_fee({e.entry, e.exit}));
        print("v1", v1::parking_fee({e.entry, e.exit, v1_vehicle}));
        print("v2", v2::parking_fee({e.entry, e.exit, v2_vehicle}));
        print("v3, city centre", v3::parking_fee({e.entry, e.exit, v3_vehicle}, v3::city_centre()));
        print("v3, station", v3::parking_fee({e.entry, e.exit, v3_vehicle}, v3::station()));
    }
}
