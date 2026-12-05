#pragma once

#include <string>
#include <string_view>

#include "course.hpp"
#include "registry.hpp"

namespace host {

// [snippet:export]
// Copies the course into the plugin API's plain data. Plugins never see
// domain::Course, so the domain can change without rebuilding them.
// Rows: the seated students as "seated", then the waitlist in order as
// "waiting 1", "waiting 2", and so on. The course is only read.
report_api::Roster to_report(const domain::Course& course);

// "roster-CS101.csv" and the report; or a message naming the formats,
// or saying that the plugin failed.
// Inputs: the registry to look `format` up in, the format name the user
// typed, and the course. All three are only borrowed for the call. The
// result is always text (its own messages end in a newline): an unknown
// format and a plugin that throws are reported in it, not thrown.
std::string export_roster(const Registry& registry, std::string_view format,
                          const domain::Course& course);
// [/snippet:export]

}  // namespace host
