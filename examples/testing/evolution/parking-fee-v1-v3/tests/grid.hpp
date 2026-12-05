#pragma once

// The stays that the comparison tests run every version over: seven entry
// times, eighteen lengths of stay, and three vehicles, 378 stays in all.
// The times sit on and around the edges of the rules: the grace period,
// whole hours, the day cap, 24 hours, midnight, and the station's bands.

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace grid {

using Time = std::chrono::local_time<std::chrono::minutes>;

enum class Kind { car, motorcycle, van };

struct Case {
    Time entry;
    Time exit;
    Kind vehicle;
};

// Converts to any version's Vehicle, whose enumerators are in the same order.
template <class Vehicle>
Vehicle as(Kind kind) {
    return static_cast<Vehicle>(static_cast<int>(kind));
}

inline std::vector<Case> cases() {
    using namespace std::chrono;
    const local_days day = local_days{2026y / March / 13};
    const minutes entries[] = {0min, 6h + 45min, 7h, 12h + 10min, 18h + 50min, 22h + 30min, 23h + 59min};
    const minutes lengths[] = {0min,  10min, 15min, 16min, 30min,         59min,
                               60min, 61min, 90min, 6h,    6h + 1min,     9h + 30min,
                               23h + 59min, 24h, 24h + 1min, 30h, 49h + 15min, days{7}};
    std::vector<Case> result;
    for (const minutes entry : entries) {
        for (const minutes length : lengths) {
            for (const Kind vehicle : {Kind::car, Kind::motorcycle, Kind::van}) {
                result.push_back({day + entry, day + entry + length, vehicle});
            }
        }
    }
    return result;
}

inline std::string describe(const Case& c) {
    using namespace std::chrono;
    static const char* const names[] = {"car", "motorcycle", "van"};
    const hh_mm_ss entry{c.entry - floor<days>(c.entry)};
    char text[80];
    std::snprintf(text, sizeof text, "%s at %02d:%02d for %d min", names[static_cast<int>(c.vehicle)],
                  static_cast<int>(entry.hours().count()), static_cast<int>(entry.minutes().count()),
                  static_cast<int>((c.exit - c.entry).count()));
    return text;
}

}  // namespace grid
