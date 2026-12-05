// PRC-08 task 2, reference solution. The parsing now reads from any
// std::istream, and the report works from a summary. The two old functions
// keep their signatures and only open the file and pass it on, so every
// caller and every characterization test (start/tests) is unchanged. New
// tests (tests/test_streams.cpp) use strings instead of files.
#pragma once

#include <fstream>
#include <istream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

namespace prc_refactor_sensor {

// What one sensor reported over the whole input.
struct SensorStats {
    int count = 0;
    double max = 0.0;
    double total = 0.0;
};

// Every sensor found, by id (std::map keeps them sorted), and how many lines
// were skipped because they did not have the form "id value".
struct ReadingSummary {
    std::map<std::string, SensorStats> sensors;
    int skipped_lines = 0;
};

// [snippet:seam]
// The seam: the rules, unchanged, reading from any input stream. The stream
// is borrowed: the caller owns it and must keep it alive during the call.
// Blank lines and lines starting with '#' are comments. A line with a missing
// or non-numeric value, or with anything after the value, is skipped.
inline ReadingSummary summarize_readings(std::istream& input) {
    ReadingSummary summary;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string id;
        double value = 0.0;
        std::string extra;
        // Read an id and a number; a third word means the line is malformed.
        if (!(fields >> id >> value) || (fields >> extra)) {
            ++summary.skipped_lines;
            continue;
        }
        // operator[] adds a zeroed SensorStats the first time an id is seen.
        SensorStats& stats = summary.sensors[id];
        if (stats.count == 0 || value > stats.max) {
            stats.max = value;
        }
        ++stats.count;
        stats.total += value;
    }
    return summary;
}

// The old entry point: opens the file, then uses the seam. Throws
// std::runtime_error if the file cannot be opened, as before.
inline ReadingSummary summarize_sensor_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open readings file: " + path);
    }
    return summarize_readings(file);
}
// [/snippet:seam]

// [snippet:report]
// The report from a summary that already exists: no input at all. One line
// per sensor whose highest reading is above the limit, in id order, then a
// line saying how many lines were skipped, if any.
inline std::string format_alarms(const ReadingSummary& summary, double limit) {
    std::ostringstream out;
    int alarms = 0;
    for (const auto& [id, stats] : summary.sensors) {
        if (stats.max > limit) {
            out << "ALARM " << id << " max " << stats.max << " over " << limit << '\n';
            ++alarms;
        }
    }
    if (alarms == 0) {
        out << "no alarms\n";
    }
    if (summary.skipped_lines > 0) {
        out << "skipped " << summary.skipped_lines << " line(s)\n";
    }
    return out.str();
}

// The old entry point, now two calls. It throws what summarize_sensor_file
// throws.
inline std::string alarm_report(const std::string& path, double limit) {
    return format_alarms(summarize_sensor_file(path), limit);
}
// [/snippet:report]

}  // namespace prc_refactor_sensor
