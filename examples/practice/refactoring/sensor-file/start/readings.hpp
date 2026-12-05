// PRC-08 task 2, start code. It works, and the characterization tests in
// tests/characterization.cpp pass, but the parsing rules can only be reached
// through a file on disk: summarize_sensor_file opens the file itself, and
// alarm_report opens it again through summarize_sensor_file. Every test has
// to write a real file first, and nothing can reuse the parsing for text that
// arrives another way.
#pragma once

#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

namespace prc_refactor_sensor {

// What one sensor reported over the whole file.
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

// Reads a file of readings, one "sensor-id value" per line. Blank lines and
// lines starting with '#' are comments. A line with a missing or non-numeric
// value, or with anything after the value, is counted as skipped. Throws
// std::runtime_error if the file cannot be opened.
inline ReadingSummary summarize_sensor_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open readings file: " + path);
    }
    ReadingSummary summary;
    std::string line;
    while (std::getline(file, line)) {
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

// One line per sensor whose highest reading is above the limit, in id order,
// then a line saying how many lines were skipped, if any. Opens the file
// through summarize_sensor_file, so it throws what that throws.
inline std::string alarm_report(const std::string& path, double limit) {
    const ReadingSummary summary = summarize_sensor_file(path);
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

}  // namespace prc_refactor_sensor
