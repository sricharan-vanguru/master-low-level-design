#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// The only header a plugin includes. It names no host or domain type,
// so a plugin can be written, built, and tested without the program.
namespace report_api {

// [snippet:version]
// Raised when the interface below changes. A plugin records the version
// it was built against; the host accepts versions from oldest_supported
// to version, and refuses others before it creates the plugin.
// constexpr makes each one a constant known when the program is compiled.
// `inline` lets this header define the variables in every file that
// includes it while the program still has exactly one of each.
inline constexpr int version = 2;           // the API this header describes
inline constexpr int oldest_supported = 1;  // version 1 plugins still load
// [/snippet:version]

// [snippet:plugin]
// What a report is made from: plain data, copied out of the domain.
// Row and Roster hold only strings, an int, and a vector: no domain type,
// no pointer into the host. A plugin gets its own copy, so nothing it
// does with the data can reach back into the course.
// One line of the report: who, and where they stand.
struct Row {
    std::string student;
    std::string place;  // "seated", or "waiting 1" for the first in line
};
// The whole report's input: the course's code and title, its number of
// seats, and one Row per student.
struct Roster {
    std::string course;  // the course code as text, such as "CS101"
    std::string title;
    int capacity;
    std::vector<Row> rows;  // the seated first, then the waitlist in order
};

// Version 1: every report plugin renders a roster.
// An abstract class: the host holds every plugin as a ReportPlugin and
// calls render without knowing which format it is talking to.
class ReportPlugin {
public:
    // The host owns each plugin through std::unique_ptr<ReportPlugin> and
    // deletes it through this base type. A virtual destructor makes that
    // delete run the real plugin's destructor too, not only this one.
    virtual ~ReportPlugin() = default;
    // Turns the roster into the finished report text. `= 0` means "no
    // body here": every plugin must write its own, and ReportPlugin
    // itself cannot be created. `const`: rendering changes nothing in the
    // plugin. A plugin may throw; the host catches it (export_roster).
    virtual std::string render(const Roster& roster) const = 0;
};

// Added in version 2, without changing ReportPlugin, so version 1
// plugins still compile and work. A plugin may also implement it; the
// host asks with dynamic_cast and uses ".txt" if it does not.
class HasFileExtension {
public:
    // Such as ".csv". The text must stay valid while the plugin exists,
    // so return a literal or a member, never a temporary string.
    // std::string_view only points at characters someone else owns; it
    // does not copy them, which is why the rule above matters.
    virtual std::string_view file_extension() const = 0;

protected:
    // Protected: only a class derived from this one can call it, so code
    // that holds a HasFileExtension* cannot delete the plugin through it
    // (that would not compile). Not virtual, because the plugin is always
    // deleted through ReportPlugin, whose destructor is virtual.
    ~HasFileExtension() = default;
};

// How a plugin introduces itself to the host.
// A plain value. The host can read name and api_version, and refuse the
// plugin, before anything of the plugin runs: only `create` runs its code.
struct PluginInfo {
    std::string name;  // what the user types, such as "csv"
    int api_version;   // the `version` the plugin was built against
    // A stored function that takes nothing and returns a new plugin
    // object. std::function can hold any callable of that shape, usually
    // a lambda. The unique_ptr in the result says the caller (the host's
    // registry) becomes the plugin object's only owner. An empty
    // std::function converts to false, which the registry checks.
    std::function<std::unique_ptr<ReportPlugin>()> create;
};
// [/snippet:plugin]

}  // namespace report_api
