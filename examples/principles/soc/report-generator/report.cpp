#include "report.hpp"

#include <charconv>
#include <map>
#include <ostream>
#include <utility>

// [snippet:parse]
// Splits one line at its two commas and its colon, checks each field, and
// either returns the Entry or sets `reason` and returns std::nullopt. Each
// check that fails leaves at once (an early return), so the code below a
// check runs only for lines that passed it.
std::optional<Entry> parse_entry(std::string_view line, std::string& reason) {
    // Find the marks. find returns a position, or npos for "not found".
    // If one mark is missing, the next search is skipped (`?:` passes the
    // npos along), so a missing comma means colon is npos too, and only
    // colon needs checking below.
    const auto c1 = line.find(',');
    const auto c2 = c1 == std::string_view::npos ? c1 : line.find(',', c1 + 1);
    const auto colon = c2 == std::string_view::npos ? c2 : line.find(':', c2 + 1);
    if (colon == std::string_view::npos) {
        reason = "expected person,week,hours:minutes";
        return std::nullopt;
    }
    // A comma at position 0 means nothing came before it: no name.
    if (c1 == 0) {
        reason = "person is missing";
        return std::nullopt;
    }
    // Digits only: from_chars would also accept a leading '-'.
    // read_int is a small helper (a lambda; [] means it uses nothing from
    // around it). It is true only if `text` is a whole non-negative number:
    // not empty, no '-', and from_chars both succeeded (ec, the error code,
    // equals std::errc{}, "no error") and used every character (ptr, where
    // it stopped, is the end). "8x", "" and "-1" are all refused. On
    // success the number is written into `value`, which is a reference.
    const auto read_int = [](std::string_view text, int& value) {
        if (text.empty() || text.front() == '-') return false;
        const char* end = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(text.data(), end, value);
        return ec == std::errc{} && ptr == end;
    };
    // The name is everything before the first comma. substr on a
    // string_view gives another view; std::string(...) copies it, so the
    // Entry owns its name after `line` is gone.
    Entry entry{std::string(line.substr(0, c1)), 0, 0};
    int hours = 0;
    int minutes = 0;
    // substr(start, length). The week is between the commas: it starts just
    // after c1 and is c2 - c1 - 1 characters long. For "Ana,1,9:30", c1 is
    // 3, c2 is 5, and colon is 7, so the week is substr(4, 1), "1".
    if (!read_int(line.substr(c1 + 1, c2 - c1 - 1), entry.week)) {
        reason = "week is not a number";
        return std::nullopt;
    }
    // Hours sit between c2 and the colon (substr(6, 1), "9"); minutes are
    // everything after the colon (substr(8), "30"), and must be 0 to 59.
    if (!read_int(line.substr(c2 + 1, colon - c2 - 1), hours) ||
        !read_int(line.substr(colon + 1), minutes) || minutes > 59) {
        reason = "time is not hours:minutes";
        return std::nullopt;
    }
    entry.minutes = hours * 60 + minutes;  // 9 * 60 + 30 = 570
    return entry;  // an Entry converts to an optional that holds it
}

// The file-level half of input: skip the header, try every other line, and
// sort the results into good entries and skipped lines.
Timesheet read_timesheet(std::istream& in) {
    Timesheet sheet;
    std::string line;
    int number = 1;  // the header is line 1, so the first entry is line 2
    std::getline(in, line);  // header
    while (std::getline(in, line)) {
        ++number;
        std::string reason;  // fresh for each line; filled in only on failure
        // `if` with a declaration: entry is the optional parse_entry returned,
        // and the test is true when it holds an Entry.
        if (auto entry = parse_entry(line, reason)) {
            // *entry is the Entry inside; std::move hands its name string to
            // the vector instead of copying it.
            sheet.entries.push_back(std::move(*entry));
        } else {
            // {number, reason} builds a SkippedLine; the reason is moved too.
            sheet.skipped.push_back({number, std::move(reason)});
        }
    }
    return sheet;
}
// [/snippet:parse]

// [snippet:rule]
// Two steps: add up each person's minutes per week, then work out overtime
// for each week. The map does the grouping and the sorting.
std::vector<WeekTotal> weekly_totals(std::span<const Entry> entries) {
    // A std::map keeps its keys sorted; a pair sorts by its first part,
    // then its second. worked[key] creates a 0 the first time a key is
    // seen, so `+=` both starts and grows each total.
    std::map<std::pair<std::string, int>, int> worked;  // ordered by person, then week
    for (const Entry& e : entries) worked[{e.person, e.week}] += e.minutes;

    // key.first is the person, key.second the week. Overtime is the time
    // above 40 hours, or 0 if there is none (`?:` picks one of the two).
    std::vector<WeekTotal> totals;
    for (const auto& [key, minutes] : worked) {
        const int overtime = minutes > regular_minutes_per_week ? minutes - regular_minutes_per_week : 0;
        totals.push_back({key.first, key.second, minutes, overtime});
    }
    return totals;
}
// [/snippet:rule]

namespace {
// 570 -> "9:30"; `width` pads the hours on the left.
std::string clock(int minutes, std::size_t width = 0) {
    std::string h = std::to_string(minutes / 60);
    if (h.size() < width) h.insert(0, width - h.size(), ' ');
    const int m = minutes % 60;
    return h + (m < 10 ? ":0" : ":") + std::to_string(m);
}

std::string padded(std::string text, std::size_t width) {
    if (text.size() < width) text.append(width - text.size(), ' ');
    return text;
}
}  // namespace

// [snippet:format]
// The text layout: a title, one line per week, then the skipped line
// numbers if there are any. Two small helpers defined above (not shown):
// padded(text, 6) adds spaces on the right up to 6 characters, and
// clock(minutes, width) turns minutes into hours:minutes, padding the
// hours on the left to `width` characters: clock(480, 2) is " 8:00" and
// clock(150) is "2:30".
std::string format_text(std::span<const WeekTotal> totals, std::span<const SkippedLine> skipped) {
    std::string out = "Overtime report\n";
    // For Ana's first week this adds "Ana    week 1  worked 42:30  overtime 2:30".
    for (const WeekTotal& t : totals) {
        out += padded(t.person, 6) + " week " + std::to_string(t.week) + "  worked " +
               clock(t.worked_minutes, 2) + "  overtime " + clock(t.overtime_minutes) + '\n';
    }
    if (!skipped.empty()) {
        out += "Skipped lines: ";
        // ", " before every number except the first: "9, 10". The reasons
        // are not shown in this format, only the line numbers.
        for (std::size_t i = 0; i < skipped.size(); ++i) {
            out += (i == 0 ? "" : ", ") + std::to_string(skipped[i].line_number);
        }
        out += '\n';
    }
    return out;
}

// The CSV layout: a header row, then one row per week with plain minutes,
// for example "Ana,1,2550,150". Skipped lines are not part of this format.
std::string format_csv(std::span<const WeekTotal> totals) {
    std::string out = "person,week,worked_minutes,overtime_minutes\n";
    for (const WeekTotal& t : totals) {
        out += t.person + ',' + std::to_string(t.week) + ',' + std::to_string(t.worked_minutes) +
               ',' + std::to_string(t.overtime_minutes) + '\n';
    }
    return out;
}
// [/snippet:format]

// [snippet:run-impl]
// Input, then the rule, then the chosen format, then one write. Each step
// gets the previous step's values; none of them knows about the others.
void run_overtime_report(std::istream& in, std::ostream& out, Format format) {
    const Timesheet sheet = read_timesheet(in);
    // sheet.entries is a vector; it converts to the span weekly_totals takes.
    const std::vector<WeekTotal> totals = weekly_totals(sheet.entries);
    // `?:` picks one format, and only the chosen one is called.
    out << (format == Format::text ? format_text(totals, sheet.skipped) : format_csv(totals));
}
// [/snippet:run-impl]
