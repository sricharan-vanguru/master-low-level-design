#include "format.hpp"

#include <cstdio>
#include <string>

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
// Returns a copy of the text that is safe to put on one line: every
// character below 0x20 (newline, tab, and the other control characters)
// becomes a visible escape, and a backslash becomes two backslashes.
// Never fails except by running out of memory (std::bad_alloc).
std::string escape_control(std::string_view text) {
    std::string out;
    out.reserve(text.size());  // usually the same length: grow the buffer once
    for (const char c : text) {
        // char may be signed, so a UTF-8 byte such as 0xC3 could read as a
        // negative number and pass `< 0x20` by mistake. As unsigned char it
        // is 0 to 255, and only the real control characters are below 0x20.
        const auto byte = static_cast<unsigned char>(c);
        if (c == '\\') {
            out += "\\\\";  // so an escape in the output always means one
        } else if (c == '\n') {
            // The two characters backslash and n, not a line break. In C++
            // source a backslash inside quotes is written twice.
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (byte < 0x20) {
            // Any other control character, as backslash, x, and two hex
            // digits: byte 0x1b (escape) becomes the four characters "\x1b".
            // snprintf writes into the small buffer, never past its size.
            char hex[8];
            std::snprintf(hex, sizeof hex, "\\x%02x", static_cast<unsigned>(byte));
            out += hex;
        } else {
            out += c;  // an ordinary character: copied unchanged
        }
    }
    return out;
}
// [/snippet:escape]

// [snippet:formatters]
// The full line for a file: time, level, logger name, message. Both
// formatters escape the message here, once, so no caller can forget to.
// Only the message is escaped; the logger name is written as it is.
std::string format_line(const Record& record) {
    std::string level(to_string(record.level));  // a string copy of the view
    level.resize(5, ' ');  // pad with spaces to 5: "INFO " and "ERROR" line up
    return format_time(record.time) + ' ' + level + ' ' + record.logger + ": " +
           escape_control(record.message);
}

// The short line for a console: no time, no padding. The std::string(...)
// around to_string is needed because a string_view cannot be joined to a
// char with +; once the left side is a std::string, each + appends.
std::string format_short(const Record& record) {
    return std::string(to_string(record.level)) + ' ' + record.logger + ": " +
           escape_control(record.message);
}
// [/snippet:formatters]

}  // namespace logging
