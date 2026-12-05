// Turning a record into one line of text.
#pragma once

#include <functional>
#include <string>

#include "record.hpp"

namespace logging {

// [snippet:format]
// A formatter has no state and one job, so it is a function, not a class.
// Formatter is a std::function: it can hold any function or lambda that
// takes a record (read only) and returns its line of text, without the
// newline. Each sink is given one, so two sinks can format the same
// record differently. format_line and format_short below both fit.
using Formatter = std::function<std::string(const Record&)>;

// "2026-03-01 09:00:00.250 WARN  payments: card declined"
// For files: everything, in fixed-width columns.
std::string format_line(const Record& record);

// "WARN payments: card declined"
// For a person watching a console.
std::string format_short(const Record& record);

// "2026-03-01 09:00:00.250", always in UTC, whatever the machine's own
// time zone is.
std::string format_time(Timestamp time);

// The message with every character below 0x20 written as an escape, so a
// message can never start a new line of its own (see the CS-04 page).
// A backslash is doubled too, so a reader can tell a real "\n" escape
// from a message that happened to contain a backslash and an n. Every
// other character, including bytes of 0x80 and above (UTF-8 letters), is
// copied as it is.
std::string escape_control(std::string_view text);
// [/snippet:format]

}  // namespace logging
