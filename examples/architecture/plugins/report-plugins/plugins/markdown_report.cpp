#include <memory>
#include <string>

#include "plugins.hpp"

namespace plugins {

namespace {

// [snippet:markdown]
// An older plugin, written against version 1: it knows nothing of
// HasFileExtension, and still works.
// It derives from ReportPlugin only, so the host's dynamic_cast to
// HasFileExtension finds nothing and the file gets the default ".txt".
class MarkdownReport final : public report_api::ReportPlugin {
public:
    // A Markdown heading, a blank line, then a table with one row per
    // student. No escaping: a "|" in a name or title would break the
    // table, which this example does not handle.
    std::string render(const report_api::Roster& roster) const override {
        std::string out = "## " + roster.course + " " + roster.title + "\n\n";
        // The table's header row, then the "|---|---|" line that Markdown
        // needs under a header to know it is a table.
        out += "| Student | Place |\n|---|---|\n";
        for (const report_api::Row& row : roster.rows) {
            out += "| " + row.student + " | " + row.place + " |\n";
        }
        return out;
    }
};
// [/snippet:markdown]

}  // namespace

report_api::PluginInfo markdown_report() {
    return {"markdown", 1, [] { return std::make_unique<MarkdownReport>(); }};
}

}  // namespace plugins
