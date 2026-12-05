// What one log statement produces, and the small types it is made of.
#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <string_view>

namespace logging {

// [snippet:record]
// How serious a record is. The names are declared from least to most
// serious, and an enum class compares by that order, so "at or above warn"
// is the plain comparison `level >= Level::warn`. (enum class keeps the
// names inside the type, so you write Level::warn, and stops a Level from
// being mixed up with an int.)
enum class Level { debug, info, warn, error };

// The name a line shows for a level, such as "WARN". A string_view is a
// read-only view of characters stored elsewhere (here, string literals
// that live for the whole program), so nothing is copied.
std::string_view to_string(Level level) noexcept;

// Milliseconds since 1970 in UTC, the precision the log lines show.
// `using` gives a long type a short name. sys_time means "a point on the
// system clock", which C++20 defines as UTC, and the milliseconds part
// fixes the unit, so the type itself says "UTC, to the millisecond".
using Timestamp = std::chrono::sys_time<std::chrono::milliseconds>;

// Where the time comes from. main passes the system clock; tests pass a
// fixed or stepping one, so every line they check is predictable. Every
// thread that logs calls it, with no lock, so it must be safe to call
// from several threads at once (system_now is). std::function<Timestamp()>
// holds anything that can be called with no arguments and returns a
// Timestamp: a plain function such as system_now, or a lambda.
using Clock = std::function<Timestamp()>;
// The real clock: the current UTC time, cut down to whole milliseconds.
Timestamp system_now();

// One log statement, complete: a sink needs nothing else to write it.
// A plain struct (an aggregate) with no behaviour. It owns its strings by
// value, so a copy is independent of the logger that made it: an async
// sink can keep a copy and write it later, on another thread.
struct Record {
    Level level = Level::info;
    std::string logger;   // the name of the logger that made it
    std::string message;
    Timestamp time{};     // `{}` starts it at zero: 1970-01-01 00:00:00.000
};
// [/snippet:record]

}  // namespace logging
