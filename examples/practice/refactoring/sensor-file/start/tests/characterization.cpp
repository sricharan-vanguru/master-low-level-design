// PRC-08 task 2: characterization tests. The start code can only read a
// file, so each test writes one to the system's temporary directory and
// removes it afterwards. The same file is built against start/ and against
// solution/, and ctest may run both at once, so each file name gets a random
// number to keep the two programs from using the same file.
#include "lld_test.hpp"
#include "readings.hpp"

#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>

using namespace prc_refactor_sensor;

namespace {

// Writes text to a new temporary file and deletes it when the object goes out
// of scope (RAII), even if a check in the middle of the test fails.
class TempFile {
public:
    explicit TempFile(const std::string& text)
        : path_(std::filesystem::temp_directory_path() /
                ("prc_refactor_sensor_" + std::to_string(std::random_device{}()) + ".txt")) {
        std::ofstream(path_) << text;
    }
    ~TempFile() {
        std::error_code ignored;  // the non-throwing overload: never throw from a destructor
        std::filesystem::remove(path_, ignored);
    }
    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;
    std::string path() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

}  // namespace

LLD_TEST(summarizes_each_sensor) {
    const TempFile file("t1 21.5\nt2 19.25\nt1 23\nt1 20\n");
    const ReadingSummary summary = summarize_sensor_file(file.path());
    LLD_CHECK_EQ(summary.sensors.size(), 2u);
    LLD_CHECK_EQ(summary.sensors.at("t1").count, 3);
    LLD_CHECK_EQ(summary.sensors.at("t1").max, 23.0);
    LLD_CHECK_EQ(summary.sensors.at("t1").total, 64.5);
    LLD_CHECK_EQ(summary.sensors.at("t2").max, 19.25);
    LLD_CHECK_EQ(summary.skipped_lines, 0);
}

LLD_TEST(the_first_reading_sets_the_max_even_when_negative) {
    const TempFile file("freezer -18.5\nfreezer -20\n");
    // Name the summary: a reference into a temporary would dangle.
    const ReadingSummary summary = summarize_sensor_file(file.path());
    LLD_CHECK_EQ(summary.sensors.at("freezer").max, -18.5);
}

LLD_TEST(skips_comments_and_counts_malformed_lines) {
    // Only a '#' in the first column is a comment; " # x" has words, so it is
    // read as id "#" and value "x", which is not a number.
    const TempFile file("# kitchen\n\nt1 abc\nt1\nt1 20 extra\n # x\nt1 21\n");
    const ReadingSummary summary = summarize_sensor_file(file.path());
    LLD_CHECK_EQ(summary.skipped_lines, 4);
    LLD_CHECK_EQ(summary.sensors.size(), 1u);
    LLD_CHECK_EQ(summary.sensors.at("t1").count, 1);
}

LLD_TEST(a_missing_file_throws) {
    LLD_CHECK_THROWS(summarize_sensor_file("/no/such/dir/readings.txt"), std::runtime_error);
    LLD_CHECK_THROWS(alarm_report("/no/such/dir/readings.txt", 30.0), std::runtime_error);
}

LLD_TEST(reports_sensors_over_the_limit_in_id_order) {
    const TempFile file("oven 230\nfridge 4.5\nboiler 81.5\nbad line here\n");
    LLD_CHECK_EQ(alarm_report(file.path(), 80.0), std::string("ALARM boiler max 81.5 over 80\n"
                                                              "ALARM oven max 230 over 80\n"
                                                              "skipped 1 line(s)\n"));
}

LLD_TEST(a_reading_equal_to_the_limit_is_not_an_alarm) {
    const TempFile file("oven 80\n");
    LLD_CHECK_EQ(alarm_report(file.path(), 80.0), std::string("no alarms\n"));
}
