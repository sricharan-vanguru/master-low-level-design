#include "format.hpp"

#include <concepts>
#include <cstdint>

#include <cstdio>
#include <string>
#include <variant>


namespace logging {

std::string_view to_string(Level level) noexcept {
    switch (level) {
        case Level::debug: return "DEBUG";
        case Level::info: return "INFO";
        case Level::warn: return "WARN";
        case Level::error: return "ERROR";
    }
    return "?";
}

Timestamp system_now() {
    return std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
}

std::string format_time(Timestamp time) {
    using namespace std::chrono;
    const sys_days day = floor<days>(time);
    const year_month_day date{day};
    const hh_mm_ss<milliseconds> clock{time - day};
    char text[32];
    std::snprintf(text, sizeof text, "%04d-%02u-%02u %02d:%02d:%02d.%03d",
                  static_cast<int>(date.year()), static_cast<unsigned>(date.month()),
                  static_cast<unsigned>(date.day()), static_cast<int>(clock.hours().count()),
                  static_cast<int>(clock.minutes().count()),
                  static_cast<int>(clock.seconds().count()),
                  static_cast<int>(clock.subseconds().count()));
    return text;
}

// [snippet:escape]
std::string escape_control(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '\\') {
            out += "\\\\";  // so an escape in the output always means one
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (byte < 0x20) {
            char hex[8];
            std::snprintf(hex, sizeof hex, "\\x%02x", static_cast<unsigned>(byte));
            out += hex;
        } else {
            out += c;
        }
    }
    return out;
}
// [/snippet:escape]

namespace {

// Calls the lambda that takes the value's kind. Each lambda below takes
// exactly one type (std::same_as), so no conversion can select it: if a
// kind is added to Value, both std::visit calls stop compiling until
// each has a lambda for it.
template <typename... F>
struct overloaded : F... {
    using F::operator()...;
};
template <typename... F>
overloaded(F...) -> overloaded<F...>;

bool key_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '.' || c == '-';
}

std::string text_key(std::string_view key) {
    std::string out(key);
    for (char& c : out) {
        if (!key_char(c)) c = '_';
    }
    return out.empty() ? "_" : out;
}

bool needs_quotes(std::string_view text) {
    if (text.empty()) return true;
    for (const char c : text) {
        if (c == ' ' || c == '=' || c == '"' || c == '\\' || static_cast<unsigned char>(c) < 0x20) {
            return true;
        }
    }
    return false;
}

std::string text_value(const Value& value) {
    return std::visit(overloaded{
                          [](const std::same_as<std::string> auto& text) {
                              if (!needs_quotes(text)) return std::string(text);
                              std::string out = "\"";
                              for (const char c : escape_control(text)) {
                                  if (c == '"') out += '\\';
                                  out += c;
                              }
                              return out + '"';
                          },
                          [](const std::same_as<std::int64_t> auto& number) {
                              return std::to_string(number);
                          },
                          [](const std::same_as<bool> auto& flag) {
                              return std::string(flag ? "true" : "false");
                          },
                      },
                      value);
}

std::string json_value(const Value& value) {
    return std::visit(overloaded{
                          [](const std::same_as<std::string> auto& text) { return json_string(text); },
                          [](const std::same_as<std::int64_t> auto& number) {
                              return std::to_string(number);
                          },
                          [](const std::same_as<bool> auto& flag) {
                              return std::string(flag ? "true" : "false");
                          },
                      },
                      value);
}

}  // namespace

// [snippet:formatters]
std::string format_line(const Record& record) {
    std::string level(to_string(record.level));
    level.resize(5, ' ');  // "INFO " and "ERROR" line up
    return format_time(record.time) + ' ' + level + ' ' + record.logger + ": " +
           escape_control(record.message) + format_fields(record.fields);
}

std::string format_short(const Record& record) {
    return std::string(to_string(record.level)) + ' ' + record.logger + ": " +
           escape_control(record.message) + format_fields(record.fields);
}
// [/snippet:formatters]

// [snippet:fields]
// The fields as text for format_line and format_short: " key=value" for
// each, in order, or "" when there are none. Two helpers (in the same
// file) keep a field from forging another: text_key turns any character
// other than a letter, digit, '_', '.', or '-' into '_' (and an empty key
// into "_"), and text_value writes a number or true/false as it is, and
// quotes text that is empty or has a space, '=', '"', a backslash, or a
// control character. So {"user", "role=admin"} becomes user="role=admin".
std::string format_fields(const std::vector<Field>& fields) {
    std::string out;
    for (const Field& field : fields) {
        // ' ' + text_key(...) works because the right side is a std::string.
        out += ' ' + text_key(field.key) + '=' + text_value(field.value);
    }
    return out;
}
// [/snippet:fields]

// [snippet:json]
// The text as a JSON string: wrapped in double quotes, with the
// characters JSON does not allow raw inside a string escaped. The idea is
// the same as escape_control, with JSON's spelling of each escape.
std::string json_string(std::string_view text) {
    std::string out = "\"";  // the opening quote
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);  // 0 to 255, as in escape_control
        if (c == '"') {
            // A quote inside the text would end the JSON string early, so it
            // is written as backslash and quote.
            out += "\\\"";
        } else if (c == '\\') {
            out += "\\\\";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (byte < 0x20) {
            // JSON's form for other control characters is backslash, u, and
            // four hex digits: 0x1b becomes the six characters "\u001b".
            char hex[8];
            std::snprintf(hex, sizeof hex, "\\u%04x", static_cast<unsigned>(byte));
            out += hex;
        } else {
            out += c;
        }
    }
    return out + '"';  // the closing quote
}

// One record as one JSON object, for programs to read:
// {"time":"...Z","level":"WARN","logger":"...","message":"...","fields":{...}}
// Every piece of text goes through json_string, so no message or field
// can break the object. Numbers and true/false are written bare.
std::string format_json(const Record& record) {
    std::string time = format_time(record.time);  // "2026-03-01 09:00:00.250"
    // The common machine-readable time form, ISO 8601, has a T between
    // date and time and Z at the end for UTC: "2026-03-01T09:00:00.250Z".
    // format_time always has exactly one space, so find never fails here.
    time[time.find(' ')] = 'T';
    // In C++ source, \" is a quote character inside a string literal.
    std::string out = "{\"time\":\"" + time + "Z\",\"level\":" + json_string(to_string(record.level)) +
                      ",\"logger\":" + json_string(record.logger) +
                      ",\"message\":" + json_string(record.message) + ",\"fields\":{";
    // The fields object: "key":value pairs, with a comma before every pair
    // except the first (JSON does not allow a trailing comma). json_value
    // writes text through json_string, and numbers and booleans bare.
    for (std::size_t i = 0; i < record.fields.size(); ++i) {
        if (i > 0) out += ',';
        out += json_string(record.fields[i].key) + ':' + json_value(record.fields[i].value);
    }
    return out + "}}";  // close the fields object, then the record object
}
// [/snippet:json]


}  // namespace logging
