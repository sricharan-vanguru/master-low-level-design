#include "export_roster.hpp"

#include <cstddef>
#include <exception>

namespace host {

report_api::Roster to_report(const domain::Course& course) {
    report_api::Roster roster{course.code().text(), course.title(), course.capacity(), {}};
    for (const domain::StudentId& student : course.seated()) {
        roster.rows.push_back({student.text(), "seated"});
    }
    std::size_t position = 1;
    for (const domain::StudentId& student : course.waitlist()) {
        roster.rows.push_back({student.text(), "waiting " + std::to_string(position++)});
    }
    return roster;
}

// [snippet:export-rules]
std::string export_roster(const Registry& registry, std::string_view format,
                          const domain::Course& course) {
    // Borrowed, not owned: the registry keeps the plugin alive, and this
    // function only uses it before returning.
    const report_api::ReportPlugin* plugin = registry.find(format);
    if (plugin == nullptr) {
        // Join the sorted names with ", " between them: nothing before the
        // first name (known is still empty), ", " before each later one.
        // With text, csv, and markdown this builds "csv, markdown, text".
        std::string known;
        for (const std::string& name : registry.names()) known += (known.empty() ? "" : ", ") + name;
        return "unknown format '" + std::string{format} + "'; try " + known + '\n';
    }
    // The host's own code, outside the try below: the plugin gets its own
    // copy, a local that lives until this function returns.
    const report_api::Roster roster = to_report(course);
    // Everything below calls the plugin, which is code the host did not
    // write: a failure in it ends this export, not the program.
    try {
        // A version 1 plugin does not implement HasFileExtension.
        // dynamic_cast asks, while the program runs, "is the object this
        // points at also a HasFileExtension?". It gives a pointer to that
        // part of the object if so, and nullptr if not; it never throws
        // for a pointer. This works because ReportPlugin has virtual
        // functions, which give each object the type information it needs.
        const auto* extension = dynamic_cast<const report_api::HasFileExtension*>(plugin);
        // The plugin's own extension if it has one, else the default.
        const std::string_view suffix = extension != nullptr ? extension->file_extension() : ".txt";
        // std::string{suffix}: in C++20, + cannot join a std::string and a
        // std::string_view, so the view is first copied into a string.
        const std::string file = "roster-" + roster.course + std::string{suffix};
        // The first line is the file name, then the plugin's report.
        return file + '\n' + plugin->render(roster);
    } catch (const std::exception& error) {
        // The plugin threw: turn it into a message. This export ends here,
        // and the caller (and the program) carries on.
        return "the " + std::string{format} + " plugin failed: " + error.what() + '\n';
    } catch (...) {
        return "the " + std::string{format} + " plugin failed\n";
    }
}
// [/snippet:export-rules]

}  // namespace host
