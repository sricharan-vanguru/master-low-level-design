#include <sstream>
#include <vector>

#include "before.hpp"
#include "lld_test.hpp"
#include "report.hpp"

// [snippet:tests]
// LLD_TEST(name) defines one test, and LLD_CHECK(condition) records a
// failure if the condition is false. Both come from the site's small test
// header, lld_test.hpp.

// The rule, with no text and no streams. Each {...} builds an Entry
// (person, week, minutes). Ana's week 1 is 25 h + 17 h = 42 h, so 2 h of
// overtime; week 2 is 1 h, so none. Two weeks, two totals, in week order.
LLD_TEST(overtime_is_time_above_forty_hours_in_one_week) {
    const std::vector<Entry> entries{{"Ana", 1, 25 * 60}, {"Ana", 1, 17 * 60}, {"Ana", 2, 60}};
    const std::vector<WeekTotal> totals = weekly_totals(entries);
    LLD_CHECK(totals.size() == 2);
    LLD_CHECK(totals[0].worked_minutes == 42 * 60);
    LLD_CHECK(totals[0].overtime_minutes == 2 * 60);
    LLD_CHECK(totals[1].overtime_minutes == 0);
}

// The edge: overtime is time *above* 40 hours, so exactly 40 gives none.
LLD_TEST(exactly_forty_hours_is_not_overtime) {
    const std::vector<Entry> entries{{"Ben", 3, 40 * 60}};
    LLD_CHECK(weekly_totals(entries)[0].overtime_minutes == 0);
}

// Parsing, one line at a time. 9:30 is 9 * 60 + 30 = 570 minutes.
// entry->person reads a field of the Entry inside the optional.
LLD_TEST(a_line_parses_into_an_entry) {
    std::string reason;
    const auto entry = parse_entry("Ana,1,9:30", reason);
    LLD_CHECK(entry.has_value());
    LLD_CHECK(entry->person == "Ana" && entry->week == 1 && entry->minutes == 570);
}

// Three bad lines, each failing a different check. The same `reason`
// string is reused: each failure overwrites it, so each check sees the
// reason for the line just parsed. (9:75 has more than 59 minutes.)
LLD_TEST(bad_lines_say_why) {
    std::string reason;
    LLD_CHECK(!parse_entry("Ana,1", reason).has_value());
    LLD_CHECK(reason == "expected person,week,hours:minutes");
    LLD_CHECK(!parse_entry("Ana,x,9:30", reason).has_value());
    LLD_CHECK(reason == "week is not a number");
    LLD_CHECK(!parse_entry("Ana,1,9:75", reason).has_value());
    LLD_CHECK(reason == "time is not hours:minutes");
}

// Cases the old function let through, easy to try now that parsing stands alone.
// "-1:30" is refused by read_int's '-' check, ",1,9:30" by c1 == 0, and
// "Ben,,8:00" because its week field is empty.
LLD_TEST(negative_times_and_missing_names_are_refused) {
    std::string reason;
    LLD_CHECK(!parse_entry("Ana,1,-1:30", reason).has_value());
    LLD_CHECK(reason == "time is not hours:minutes");
    LLD_CHECK(!parse_entry(",1,9:30", reason).has_value());
    LLD_CHECK(reason == "person is missing");
    LLD_CHECK(!parse_entry("Ben,,8:00", reason).has_value());
    LLD_CHECK(reason == "week is not a number");
}

// Formatting, from values made up in the test: no file and no parsing.
// 42 * 60 + 30 = 2550 minutes worked and 150 minutes (2:30) of overtime.
// The name is padded to 6 characters, and line 9 is listed as skipped.
LLD_TEST(the_text_report_pads_hours_and_lists_skipped_lines) {
    const std::vector<WeekTotal> totals{{"Ana", 1, 42 * 60 + 30, 150}};
    const std::vector<SkippedLine> skipped{{9, "time is not hours:minutes"}};
    LLD_CHECK(format_text(totals, skipped) ==
              "Overtime report\n"
              "Ana    week 1  worked 42:30  overtime 2:30\n"
              "Skipped lines: 9\n");
}

// The same kind of values in CSV: plain minutes, no hours:minutes.
LLD_TEST(the_csv_report_gives_plain_minutes) {
    const std::vector<WeekTotal> totals{{"Ana", 1, 42 * 60 + 30, 150}, {"Ben", 1, 16 * 60, 0}};
    LLD_CHECK(format_csv(totals) ==
              "person,week,worked_minutes,overtime_minutes\n"
              "Ana,1,2550,150\n"
              "Ben,1,960,0\n");
}

// The whole pipeline gives what the old function gave, for a sheet with
// one overtime week (41:05), one bad line (line 3, "x"), and one short week.
LLD_TEST(the_separated_design_prints_what_the_old_function_printed) {
    const std::string sheet = "person,week,worked\nAna,1,41:05\nBen,2,x\nBen,2,3:00\n";
    std::istringstream a{sheet};
    std::istringstream b{sheet};
    // An ostringstream collects what is written to it; .str() gives it back.
    std::ostringstream after;
    run_overtime_report(b, after, Format::text);

    // The old function can only write to std::cout, so the test has to
    // capture std::cout: rdbuf(x) makes std::cout write into x and returns
    // the buffer it used before, which is put back straight afterwards.
    // This awkward step is the cost of output being hard-wired.
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
    before::overtime_report(a);
    std::cout.rdbuf(old);

    LLD_CHECK(captured.str() == after.str());
}
// [/snippet:tests]
