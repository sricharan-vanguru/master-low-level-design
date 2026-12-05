// PRC-08 task 2: tests the seam made possible. No files: the input is a
// string stream, and the report is checked from a summary built by hand.
#include "lld_test.hpp"
#include "readings.hpp"

#include <sstream>
#include <string>

using namespace prc_refactor_sensor;

namespace {
ReadingSummary summarize_text(const std::string& text) {
    std::istringstream input(text);  // lives until the call below returns
    return summarize_readings(input);
}
}  // namespace

LLD_TEST(reads_from_a_string_stream) {
    const ReadingSummary summary = summarize_text("t1 21.5\nt2 19.25\nt1 23\n");
    LLD_CHECK_EQ(summary.sensors.at("t1").count, 2);
    LLD_CHECK_EQ(summary.sensors.at("t1").total, 44.5);
    LLD_CHECK_EQ(summary.sensors.at("t2").max, 19.25);
}

LLD_TEST(edge_cases_are_cheap_to_list_now) {
    // Each summary is named: LLD_CHECK_EQ keeps a reference to its argument,
    // and a reference into a temporary summary would dangle.
    const ReadingSummary empty = summarize_text("");
    LLD_CHECK_EQ(empty.sensors.size(), 0u);
    const ReadingSummary spaces = summarize_text("   \n");  // spaces only: no id
    LLD_CHECK_EQ(spaces.skipped_lines, 1);
    const ReadingSummary no_newline = summarize_text("t1 21");  // no final newline
    LLD_CHECK_EQ(no_newline.sensors.at("t1").count, 1);
    const ReadingSummary windows = summarize_text("t1 21\r\n");  // \r is whitespace to >>
    LLD_CHECK_EQ(windows.skipped_lines, 0);
    const ReadingSummary exponent = summarize_text("t1 1e2\n");
    LLD_CHECK_EQ(exponent.sensors.at("t1").max, 100.0);
}

LLD_TEST(format_alarms_needs_no_input_at_all) {
    ReadingSummary summary;
    summary.sensors["oven"] = SensorStats{1, 230.0, 230.0};
    summary.sensors["fridge"] = SensorStats{2, 4.5, 8.0};
    LLD_CHECK_EQ(format_alarms(summary, 80.0), std::string("ALARM oven max 230 over 80\n"));
    LLD_CHECK_EQ(format_alarms(summary, 300.0), std::string("no alarms\n"));
    summary.skipped_lines = 2;
    LLD_CHECK_EQ(format_alarms(summary, 300.0), std::string("no alarms\nskipped 2 line(s)\n"));
}
