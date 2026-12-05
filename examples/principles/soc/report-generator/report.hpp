#pragma once

#include <istream>
#include <ostream>
#include <span>
#include <string>

#include "overtime.hpp"
#include "timesheet.hpp"

// [snippet:report]
// Output formats: how results look. They compute nothing. Each returns
// the whole report as a string instead of writing it to a stream, so a
// test can compare it directly and the caller decides where it goes.
[[nodiscard]] std::string format_text(std::span<const WeekTotal> totals,
                                      std::span<const SkippedLine> skipped);
[[nodiscard]] std::string format_csv(std::span<const WeekTotal> totals);
// [/snippet:report]

// [snippet:run]
// Orchestration: the order of the steps, and where input comes from and
// output goes to. No rules and no formatting of its own.
enum class Format { text, csv };
// Reads from `in`, writes the report to `out`. Taking both streams as
// parameters (instead of opening a file or using std::cout) lets main pass
// std::cout and a test pass a string stream.
void run_overtime_report(std::istream& in, std::ostream& out, Format format);
// [/snippet:run]
