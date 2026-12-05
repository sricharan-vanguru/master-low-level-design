#pragma once

#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// [snippet:timesheet]
// Input: turning text into entries. Knows the file format; knows nothing
// about overtime or about how the report looks.
//
// These are plain structs: values with public fields and no rules to
// protect, passed from one step to the next. The `= 0` gives each number
// a starting value.

// One line of the file, read: who, which week, how long that day.
struct Entry {
    std::string person;
    int week = 0;
    int minutes = 0;  // worked that day
};

// A line that could not be read: its number in the file (the header is
// line 1) and why. Kept as data, not text, so each format decides how to
// show it.
struct SkippedLine {
    int line_number = 0;
    std::string reason;
};

// Everything read from one file: the good entries and the bad lines.
struct Timesheet {
    std::vector<Entry> entries;
    std::vector<SkippedLine> skipped;
};

// "Ana,1,9:30" -> Entry{"Ana", 1, 570}, since 9 * 60 + 30 = 570. Empty
// (std::nullopt) if the line is not in that form; `reason` then says why.
// `reason` is an out-parameter: a string the caller owns, which this
// function fills in on failure and leaves alone on success. std::string_view
// lets the caller pass any text without a copy.
[[nodiscard]] std::optional<Entry> parse_entry(std::string_view line, std::string& reason);

// Reads a header line, then one entry per line. Never throws for bad lines;
// they are collected in `skipped`.
[[nodiscard]] Timesheet read_timesheet(std::istream& in);
// [/snippet:timesheet]
