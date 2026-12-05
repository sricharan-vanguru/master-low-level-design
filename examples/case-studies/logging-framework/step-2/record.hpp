// What one log statement produces, and the small types it is made of.
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace logging {

// [snippet:record]
// Ordered, so "at or above warn" is a comparison.
enum class Level { debug, info, warn, error };

std::string_view to_string(Level level) noexcept;

// Milliseconds since 1970 in UTC, the precision the log lines show.
using Timestamp = std::chrono::sys_time<std::chrono::milliseconds>;

// Where the time comes from. main passes the system clock; tests pass a
// fixed or stepping one, so every line they check is predictable. Every
// thread that logs calls it, with no lock, so it must be safe to call
// from several threads at once (system_now is).
using Clock = std::function<Timestamp()>;
Timestamp system_now();
// [/snippet:record]

// [snippet:field]
// Step 2: a value a program can search for, kept apart from the message.
// A std::variant holds exactly one of the listed types at a time: here a
// piece of text, a 64-bit integer, or true/false. It remembers which one
// it holds, so a formatter can write 42 as a number and "42" as text.
using Value = std::variant<std::string, std::int64_t, bool>;

// One key and its value, such as order=42. A caller usually writes it as
// a brace pair, {"order", 42}, and the matching constructor below is
// chosen from the type of the second part.
struct Field {
    // One constructor per kind of value the caller may pass. Without the
    // const char* one, Field("card", "visa") would pick bool: a pointer
    // converts to bool by a standard conversion, which beats the
    // user-defined conversion to std::string. The int one exists because
    // 42 is an int, and int converts equally well to std::int64_t and to
    // bool, so without it {"order", 42} would be ambiguous and not compile.
    // Each constructor moves the name into `key` instead of copying it.
    Field(std::string name, std::string text) : key(std::move(name)), value(std::move(text)) {}
    Field(std::string name, const char* text) : key(std::move(name)), value(std::string(text)) {}
    Field(std::string name, std::int64_t number) : key(std::move(name)), value(number) {}
    Field(std::string name, int number) : key(std::move(name)), value(std::int64_t{number}) {}
    Field(std::string name, bool flag) : key(std::move(name)), value(flag) {}

    std::string key;
    Value value;

    // `= default` asks the compiler to write ==: two fields are equal when
    // their keys and values are equal. The tests use it.
    bool operator==(const Field&) const = default;
};


// One log statement, complete: a sink needs nothing else to write it.
struct Record {
    Level level = Level::info;
    std::string logger;   // the name of the logger that made it
    std::string message;
    Timestamp time{};
    // No `{}` here on purpose: with the project's warnings, any place that
    // brace-initialises a Record without saying its fields fails to build.
    std::vector<Field> fields;  // step 2; in the order the caller gave them
};
// [/snippet:field]

}  // namespace logging
