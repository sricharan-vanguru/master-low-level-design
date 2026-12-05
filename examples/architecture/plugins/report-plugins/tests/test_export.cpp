#include <memory>
#include <stdexcept>
#include <string>

#include "export_roster.hpp"
#include "lld_test.hpp"
#include "plugins.hpp"
#include "registry.hpp"

namespace {

domain::Course course() {
    domain::Course course{*domain::CourseCode::parse("CS101"), "Software Design", 1};
    course.enroll(*domain::StudentId::parse("S1"));
    course.enroll(*domain::StudentId::parse("S2"));
    return course;
}

}  // namespace

class Failing final : public report_api::ReportPlugin {
public:
    std::string render(const report_api::Roster&) const override {
        throw std::runtime_error("template missing");
    }
};

// [snippet:export-tests]
// course(), defined above, makes CS101 with one seat: S1 is seated and S2
// is waiting. Failing, also above, is a plugin whose render always throws
// std::runtime_error("template missing").

// Proves: to_report puts the seated student first, then the waitlist,
// and words the place as "waiting 1".
LLD_TEST(the_roster_lists_the_seated_then_the_waitlist_in_order) {
    const report_api::Roster roster = host::to_report(course());
    // std::size_t{2}: the same type as size(), so the two compare cleanly.
    LLD_CHECK_EQ(roster.rows.size(), std::size_t{2});
    LLD_CHECK_EQ(roster.rows[0].place, std::string{"seated"});
    LLD_CHECK_EQ(roster.rows[1].student, std::string{"S2"});
    LLD_CHECK_EQ(roster.rows[1].place, std::string{"waiting 1"});
}

// Proves: a plugin without HasFileExtension gets ".txt" in its file name.
LLD_TEST(a_version_1_plugin_gets_the_default_extension) {
    host::Registry registry;
    registry.add(plugins::markdown_report());
    const std::string out = host::export_roster(registry, "markdown", course());
    // substr(0, find('\n')) keeps the text before the first newline: the
    // file-name line.
    LLD_CHECK_EQ(out.substr(0, out.find('\n')), std::string{"roster-CS101.txt"});
}

// Proves: an unknown format is answered with the registered names
// (here only markdown), not with an exception.
LLD_TEST(an_unknown_format_names_the_ones_there_are) {
    host::Registry registry;
    registry.add(plugins::markdown_report());
    LLD_CHECK_EQ(host::export_roster(registry, "xml", course()),
                 std::string{"unknown format 'xml'; try markdown\n"});
}

// Sets up: Failing, registered as "broken". Proves: its exception from
// render becomes the returned message, and the test keeps running.
LLD_TEST(a_plugin_that_fails_while_rendering_does_not_stop_the_program) {
    host::Registry registry;
    // The braces build the PluginInfo in place: name, version, factory.
    registry.add({"broken", 2, [] { return std::make_unique<Failing>(); }});
    LLD_CHECK_EQ(host::export_roster(registry, "broken", course()),
                 std::string{"the broken plugin failed: template missing\n"});
}
// [/snippet:export-tests]
