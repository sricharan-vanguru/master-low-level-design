#include <iostream>
#include <stdexcept>
#include <string>

#include "builtin_plugins.hpp"
#include "export_roster.hpp"
#include "plugins.hpp"
#include "registry.hpp"

namespace {

domain::StudentId id(const char* text) { return *domain::StudentId::parse(text); }

// [snippet:newer-plugin]
// A plugin built against a newer SDK than this program's. The host must
// refuse it without creating it.
// Its PluginInfo says API 3, one more than this program's version 2. Its
// factory throws, so if the registry ever called it, the refusal message
// would say "it failed to start" instead of naming the version.
// `-> std::unique_ptr<...>` states the lambda's return type: a body with
// no return statement would otherwise make it void, which `create` cannot hold.
report_api::PluginInfo plugin_from_a_newer_sdk() {
    return {"sheets", 3, []() -> std::unique_ptr<report_api::ReportPlugin> {
                throw std::logic_error("a refused plugin must not be created");
            }};
}
// [/snippet:newer-plugin]

}  // namespace

// [snippet:main]
// Builds one course, fills the registry, then exports the course in four
// formats. The registry is a local here: it owns the plugin objects, and
// they are destroyed when main returns.
int main() {
    // parse returns an optional (a code, or nothing if the text is not a
    // valid code). `*` takes the code out; "CS101" is valid, so it is
    // there. The helper id(), above, does the same for a StudentId. Two
    // seats: S1 and S2 are seated, and S3 goes on the waitlist.
    domain::Course course{*domain::CourseCode::parse("CS101"), "Software Design", 2};
    for (const char* student : {"S1", "S2", "S3"}) course.enroll(id(student));

    host::Registry registry;
    std::cout << "plugins:\n";
    // text, csv, and markdown, all accepted: three "accepted" lines.
    for (const std::string& message : host::add_builtin_plugins(registry)) {
        std::cout << "  " << message << '\n';
    }
    std::cout << "  " << registry.add(plugins::csv_report()).message << '\n';  // a second csv
    std::cout << "  " << registry.add(plugin_from_a_newer_sdk()).message << '\n';

    // "xml" is not registered, so its export prints the known formats.
    for (const char* format : {"text", "csv", "markdown", "xml"}) {
        std::cout << "> export " << format << '\n' << host::export_roster(registry, format, course);
    }
}
// [/snippet:main]
