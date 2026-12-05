// Turning a record into one line of text.
#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>


#include "record.hpp"

namespace logging {

// [snippet:format]
// A formatter has no state and one job, so it is a function, not a class.
using Formatter = std::function<std::string(const Record&)>;

// "2026-03-01 09:00:00.250 WARN  payments: card declined order=42"
// For files read by people: everything, in fixed-width columns.
// Step 2: the fields follow the message, as key=value.
std::string format_line(const Record& record);

// "WARN payments: card declined order=42"
// For a person watching a console.
std::string format_short(const Record& record);

// "2026-03-01 09:00:00.250", always in UTC.
std::string format_time(Timestamp time);

// The message with every character below 0x20 written as an escape, so a
// message can never start a new line of its own (see the CS-04 page).
std::string escape_control(std::string_view text);
// [/snippet:format]

// [snippet:format-step2]
// Step 2. ' order=42 card=visa note="two words"': a space before each
// field. A key keeps only letters, digits, '_', '.', and '-' (anything
// else becomes '_'). A text value is quoted, with '"' and '\' escaped,
// if it is empty or has a space, '=', '"', '\', or a control character.
std::string format_fields(const std::vector<Field>& fields);

// One JSON object per line, for programs:
// {"time":"2026-03-01T09:00:00.250Z","level":"WARN","logger":"payments",
//  "message":"card declined","fields":{"order":42,"card":"visa"}}
// The fields have an object of their own, so a field called "message"
// cannot replace the message.
std::string format_json(const Record& record);

// The text as a JSON string, quotes included, with '"', '\', and every
// character below 0x20 escaped. Bytes from 0x80 up are copied as they
// are, so the text must be UTF-8 for the line to be valid JSON.
std::string json_string(std::string_view text);
// [/snippet:format-step2]

}  // namespace logging
