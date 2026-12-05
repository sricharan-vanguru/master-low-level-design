#pragma once

#include <charconv>
#include <iomanip>
#include <iostream>
#include <istream>
#include <map>
#include <string>
#include <utility>

// [snippet:before]
// Before: one function reads, parses, applies the overtime rule, formats,
// and prints. Each concern is a few lines, all tangled together.
namespace before {

// Reads lines like "Ana,1,9:30" (person, week, hours:minutes worked that
// day) after one header line, adds up the time per person per week, and
// prints each week's total and overtime (time above 40 hours) to
// std::cout. Lines it cannot read are listed by number at the end. For
// well-formed lines its output is right, and the new design must match
// it; the trouble is that all four concerns are mixed in one body, so none
// can be changed or tested alone. `inline` lets the body sit in a header.
inline void overtime_report(std::istream& in) {
    // A std::map keeps its keys sorted. The key is a pair (person, week),
    // so the report comes out ordered by person, then by week. The value
    // is the minutes worked that week.
    std::map<std::pair<std::string, int>, int> minutes;  // (person, week) -> minutes
    std::string line;
    std::string skipped;  // the bad line numbers, already as text: "9, 10"
    int number = 0;       // the number of the line just read; the header is 1
    std::getline(in, line);  // header
    ++number;
    // getline reads one line into `line` and is false at the end of input.
    while (std::getline(in, line)) {
        ++number;
        // Find the two commas and the colon. find returns the position, or
        // std::string::npos ("not found"). Each search starts one place
        // after the previous mark.
        const auto c1 = line.find(',');
        const auto c2 = line.find(',', c1 + 1);
        const auto colon = line.find(':', c2 + 1);
        int week = 0, h = 0, m = 0;
        // A pointer to the first character, so `s + i` is the address of
        // character i. from_chars works on a [first, last) pointer range.
        const char* s = line.data();
        // Skip the line if a mark is missing, or if a number does not fill
        // its whole field. std::from_chars reads an int from the range and
        // returns `ptr`, where it stopped; ptr equal to the field's end
        // means every character was used. `||` stops at the first true
        // test, so from_chars only runs once all three marks were found.
        // Flaws hide here: the error code is never checked, and for an
        // empty field ptr is already at the end, so "Ben,,8:00" is read as
        // week 0. A leading '-' is accepted, so "-1:30" adds -30 minutes,
        // and ",1,9:30" is kept with an empty name.
        if (c1 == std::string::npos || c2 == std::string::npos || colon == std::string::npos ||
            std::from_chars(s + c1 + 1, s + c2, week).ptr != s + c2 ||
            std::from_chars(s + c2 + 1, s + colon, h).ptr != s + colon ||
            std::from_chars(s + colon + 1, s + line.size(), m).ptr != s + line.size() || m > 59) {
            // Output format, mixed into input: ", " goes before every
            // number except the first.
            skipped += (skipped.empty() ? "" : ", ") + std::to_string(number);
            continue;  // on to the next line
        }
        // The domain rule's first half, inside the reading loop: add this
        // day's minutes to the (person, week) total. operator[] creates
        // the entry with 0 the first time a key is seen.
        minutes[{line.substr(0, c1), week}] += h * 60 + m;
    }
    // Orchestration: the output always goes to std::cout.
    std::cout << "Overtime report\n";
    // Each map element is a (key, value) pair; the structured binding names
    // them `key` (person, week) and `worked` (minutes).
    for (const auto& [key, worked] : minutes) {
        // The domain rule's second half, inside the printing loop: time
        // above 40 hours (2400 minutes) is overtime, otherwise none.
        const int overtime = worked > 40 * 60 ? worked - 40 * 60 : 0;
        // Output format: the name left-aligned in 6 columns, the hours
        // right-aligned in 2, and minutes as two digits. worked / 60 is
        // whole hours and worked % 60 the minutes left over (2550 gives
        // 42 and 30). setw applies to the next value only; setfill('0')
        // pads minutes like 5 to "05" and must be set back to ' ' after.
        std::cout << std::left << std::setw(6) << key.first << " week " << key.second
                  << "  worked " << std::right << std::setw(2) << worked / 60 << ':'
                  << std::setfill('0') << std::setw(2) << worked % 60 << std::setfill(' ')
                  << "  overtime " << overtime / 60 << ':' << std::setfill('0') << std::setw(2)
                  << overtime % 60 << std::setfill(' ') << '\n';
    }
    if (!skipped.empty()) std::cout << "Skipped lines: " << skipped << '\n';
}

}  // namespace before
// [/snippet:before]
