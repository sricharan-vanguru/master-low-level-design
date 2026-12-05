#pragma once

// Primitive obsession: a delivery fee from bare numbers, and the same fee
// from types that say what each number is.

#include <chrono>
#include <cmath>
#include <cstdint>

namespace primitive_obsession {

namespace flawed {
// [snippet:flawed]
// FLAWED (shown as a smell; do not copy). Every input is a bare number, and
// what each one means lives only in this comment:
// distance in km; minutes until the courier collects; priority 0 normal,
// 1 high; basket total in dollars. Returns the fee in dollars.
// Rules: free for a basket of 30 dollars or more; otherwise 2 dollars, plus
// 50 cents per started km beyond the first 2 km, plus 1.50 for high
// priority, plus 1 dollar if pick-up is less than 15 minutes away.
// Where it goes wrong: distance and basket are both double, so a call
// with the two swapped compiles silently and returns a wrong fee. The
// int minutes can also take the double distance, losing its fraction,
// with a warning only under -Wconversion. Priority is an int, so 2 or -1
// is accepted and quietly treated as normal. The result is a double
// number of dollars, which each caller rounds in its own way.
inline double delivery_fee(double distance, int minutes, int priority, double basket) {
    // A big enough basket delivers free, whatever the other inputs say.
    if (basket >= 30.0) {
        return 0.0;
    }
    double fee = 2.0;
    if (distance > 2.0) {
        // std::ceil rounds up: 2.1 km is 0.1 km beyond the first 2, and
        // ceil(0.1) is 1, so it is charged as one started km.
        fee += 0.5 * std::ceil(distance - 2.0);  // per started km
    }
    // A magic number: only 1 means high, and nothing stops a caller
    // from passing any other int.
    if (priority == 1) {
        fee += 1.5;
    }
    if (minutes < 15) {
        fee += 1.0;  // a rush job
    }
    return fee;
}
// [/snippet:flawed]
}  // namespace flawed

namespace fixed {
// [snippet:fixed]
// A sum of money as a whole number of cents. Whole cents mean no rounding:
// 10.05 dollars is exactly Cents{1'005}. std::int64_t is a 64-bit integer,
// big enough for any realistic amount.
// explicit, so that a caller has to name the type: a bare {2'500} would
// otherwise turn into either one.
struct Cents {
    explicit Cents(std::int64_t cents) : value(cents) {}
    std::int64_t value;
    // `= default` asks the compiler to write ==, comparing `value`, so a
    // test can check that two fees are equal. Declared as a friend inside
    // the struct, it is found whenever two Cents are compared.
    friend bool operator==(Cents, Cents) = default;
};

// A distance as a whole number of metres. It is a different type from
// Cents, even though both hold one integer, so one cannot be passed
// where the other is expected.
struct Metres {
    explicit Metres(std::int64_t metres) : value(metres) {}
    std::int64_t value;
};

// The two priorities, by name. Unlike the flawed int, there is no third
// value to pass by mistake.
enum class Priority { normal, high };

// The same rules as the flawed version, with each input in its own type.
// A swapped argument is now a compile error, because no parameter accepts
// another parameter's type. std::chrono::minutes is the standard library's
// type for a number of minutes. Returns the fee in cents. The 1'000 style
// is a C++14 digit separator: the ' is ignored and only helps reading.
inline Cents delivery_fee(Metres distance, std::chrono::minutes until_pickup, Priority priority,
                          Cents basket) {
    // 3'000 cents is 30 dollars: free delivery, as before.
    if (basket.value >= 3'000) {
        return Cents{0};
    }
    std::int64_t fee = 200;
    if (distance.value > 2'000) {
        // Integer division rounds down, so adding 999 first makes it round
        // up: one started km. For 2'001 m: (1 + 999) / 1'000 is 1; for
        // 3'000 m: (1'000 + 999) / 1'000 is still 1; for 3'001 m it is 2.
        const std::int64_t started_km = (distance.value - 2'000 + 999) / 1'000;
        fee += 50 * started_km;
    }
    if (priority == Priority::high) {
        fee += 150;
    }
    // Compares two durations; std::chrono::minutes{15} is fifteen minutes.
    if (until_pickup < std::chrono::minutes{15}) {
        fee += 100;
    }
    return Cents{fee};
}
// [/snippet:fixed]
}  // namespace fixed

}  // namespace primitive_obsession
