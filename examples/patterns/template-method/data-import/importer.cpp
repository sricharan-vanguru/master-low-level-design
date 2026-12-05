#include "importer.hpp"

#include <optional>
#include <string>
#include <utility>

#include "text.hpp"

namespace {
// The checks every format shares. Returns the reason to reject, if any.
std::optional<std::string> problem_with(const Member& member, const MemberDirectory& directory) {
    if (member.name.empty()) {
        return "name is empty";
    }
    if (member.email.find('@') == std::string::npos) {
        return "email has no '@'";
    }
    if (directory.contains(member.id)) {
        return "duplicate id " + std::to_string(member.id);
    }
    return std::nullopt;
}
}  // namespace

// [snippet:run]
// The template method. Every import, whatever the format, goes through
// these five steps in this order. Calls to split_records, is_header, and
// parse_record are virtual calls: they run the version of the format this
// importer really is (CsvImporter or KeyValueImporter). The rest is
// written once, here.
// Input: the text and the directory to add to. Result: the report. A bad
// record is reported and skipped. Only ParseError is caught; any other
// exception (out of memory, say) leaves run, and members stored before it
// stay stored.
ImportReport Importer::run(std::string_view text, MemberDirectory& directory) const {
    ImportReport report;
    const std::vector<std::string_view> records = split_records(text);  // step 1: format
    for (std::size_t i = 0; i < records.size(); ++i) {
        const std::string_view record = trim(records[i]);
        // A blank record is skipped silently, before the hook is even asked.
        if (record.empty() || is_header(i, record)) {  // step 2: hook
            continue;
        }
        try {
            Member member = parse_record(record);  // step 3: format
            // problem_with (above, in this file) returns an empty
            // std::optional if the member is fine, or the reason to reject
            // it. Declaring `problem` inside the `if` keeps it local to the
            // check, and an optional that holds a reason counts as true.
            // *problem is the reason string inside it.
            if (const auto problem = problem_with(member, directory)) {  // step 4: shared
                report.rejected.push_back({i + 1, *problem});
                continue;  // on to the next record; this one is not stored
            }
            // Step 4 already ruled out a duplicate id, so add() does not
            // throw here. std::move hands over the strings without copying.
            directory.add(std::move(member));  // step 5: shared
            ++report.imported;
        } catch (const ParseError& error) {
            // Thrown by parse_record (or parse_id inside it): this record
            // could not be read. Report it, 1-based, and carry on.
            report.rejected.push_back({i + 1, error.what()});
        }
    }
    return report;
}

// The hook's default. The parameter names are in /* */ comments because
// this version does not use them; leaving them unnamed avoids an "unused
// parameter" warning while still saying what they are.
bool Importer::is_header(std::size_t /*index*/, std::string_view /*record*/) const {
    return false;  // most formats have no header
}
// [/snippet:run]
