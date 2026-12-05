#include <memory>
#include <string>
#include <string_view>

#include "plugins.hpp"

namespace plugins {

namespace {

// [snippet:csv]
// A field with a comma, a quote, or a line break is quoted, and quotes
// inside it are doubled, so a title like "Design, Part 1" stays one field.
// Input: the text of one cell. Result: that text as CSV wants it, either
// unchanged or wrapped in quotes. No text is refused.
std::string field(std::string_view text) {
    // find_first_of looks for any one of the four characters (comma,
    // quote, carriage return, newline) and returns npos ("not found") if
    // there is none. Then the text is safe as it is: return a copy.
    if (text.find_first_of(",\"\r\n") == std::string_view::npos) return std::string{text};
    std::string quoted = "\"";  // the opening quote
    // Copy the text one character at a time. A quote is written twice
    // (CSV's way of saying "a quote inside the field"); any other
    // character is copied as it is. std::string{c} makes a one-character
    // string, so both sides of the ?: have the same type.
    for (const char c : text) quoted += (c == '"') ? std::string{"\"\""} : std::string{c};
    return quoted + '"';  // the closing quote
}

// The CSV format. `final`: nothing may derive from it. It inherits from
// both interfaces: ReportPlugin (every plugin) and HasFileExtension (the
// optional version 2 capability), so the host can ask it for ".csv".
class CsvReport final : public report_api::ReportPlugin, public report_api::HasFileExtension {
public:
    // One header line, then one line per row. The course and title are
    // repeated on every line, so each line makes sense on its own in a
    // spreadsheet. Every value goes through field(). `override` asks the
    // compiler to check that this really replaces render from the base.
    std::string render(const report_api::Roster& roster) const override {
        std::string out = "course,title,student,place\n";
        for (const report_api::Row& row : roster.rows) {
            out += field(roster.course) + ',' + field(roster.title) + ',' + field(row.student) + ',' +
                   field(row.place) + '\n';
        }
        return out;
    }
    // A string literal lives for the whole program, so the view the host
    // receives can never point at freed memory.
    std::string_view file_extension() const override { return ".csv"; }
};
// [/snippet:csv]

}  // namespace

// The entry point: the name "csv", built against API 2, and a lambda
// that makes a new CsvReport each time it is called. The braces fill the
// three PluginInfo members in order.
report_api::PluginInfo csv_report() {
    return {"csv", 2, [] { return std::make_unique<CsvReport>(); }};
}

}  // namespace plugins
