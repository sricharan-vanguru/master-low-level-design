#include "before.hpp"

#include <map>
#include <string>
#include <utility>

#include "text.hpp"

namespace before {

// [snippet:before-csv]
// The first version: one function that does the whole CSV import, from
// raw text to stored members. Input: the text (one member per line,
// "id,name,email", maybe with a header line first) and the directory to
// add to. Result: a report of how many were stored and which lines were
// refused, and why. A bad line is reported and the loop moves on to the
// next one. The next function is a copy of this one with the reading
// part changed, and that copy is where the trouble starts.
ImportReport import_csv(std::string_view text, MemberDirectory& directory) {
    ImportReport report;
    // Cut the text at each newline. The pieces are std::string_view: views
    // into `text` itself, so nothing is copied (see text.hpp).
    const std::vector<std::string_view> lines = split(text, '\n');
    for (std::size_t i = 0; i < lines.size(); ++i) {
        // trim drops spaces, tabs, and '\r' from both ends of the line.
        const std::string_view line = trim(lines[i]);
        // Skip blank lines, and the header, which can only be the first line.
        if (line.empty() || (i == 0 && line.starts_with("id,"))) {
            continue;
        }
        // Everything that can go wrong while reading the line throws
        // ParseError; the catch at the bottom turns it into a rejection.
        try {
            const std::vector<std::string_view> fields = split(line, ',');
            if (fields.size() != 3) {
                throw ParseError{"expected 3 fields, found " + std::to_string(fields.size())};
            }
            // parse_id throws ParseError unless the text is a positive whole
            // number. std::string{...} copies each view into a string the
            // Member owns, so the member does not depend on `text`.
            Member member{parse_id(trim(fields[0])), std::string{trim(fields[1])},
                          std::string{trim(fields[2])}};
            // The shared rules, written out here. The record number is
            // `i + 1` because people count lines from 1, not 0. The braces
            // `{i + 1, "..."}` make the Rejection (record, reason) that is pushed.
            if (member.name.empty()) {
                report.rejected.push_back({i + 1, "name is empty"});
            } else if (member.email.find('@') == std::string::npos) {
                report.rejected.push_back({i + 1, "email has no '@'"});
            } else if (directory.contains(member.id)) {
                // Checking first means add() below never sees a duplicate,
                // so it never throws here.
                report.rejected.push_back({i + 1, "duplicate id " + std::to_string(member.id)});
            } else {
                // std::move hands the member's strings to the directory
                // instead of copying them; `member` is not used again.
                directory.add(std::move(member));
                ++report.imported;
            }
        } catch (const ParseError& error) {
            // error.what() is the message the throw was given.
            report.rejected.push_back({i + 1, error.what()});
        }
    }
    return report;
}
// [/snippet:before-csv]

// [snippet:before-key-value]
// The second version, written later by copying import_csv and changing how
// the text is read. Each member is a block of "key: value" lines, and a
// blank line separates the blocks. The reading part is new; the checking
// part was copied by hand, and two things were lost on the way (marked
// below). Same inputs and result as import_csv.
ImportReport import_key_value(std::string_view text, MemberDirectory& directory) {
    ImportReport report;
    // One view per block of non-blank lines; blank blocks never appear.
    const std::vector<std::string_view> blocks = split_blocks(text);
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        try {
            // Key to value, for this block only. std::less<> lets
            // fields.contains("id") compare the text "id" with the stored
            // keys directly, without first building a std::string from it.
            std::map<std::string, std::string, std::less<>> fields;
            for (const std::string_view line : split(blocks[i], '\n')) {
                // find returns npos ("not found") when the line has no ':'.
                const std::size_t colon = line.find(':');
                if (colon == std::string_view::npos) {
                    throw ParseError{"expected 'key: value'"};
                }
                // Left of the colon is the key, right of it the value, both
                // trimmed and copied into strings. fields[key] adds the key
                // if it is new; a key that appears twice keeps the last value.
                fields[std::string{trim(line.substr(0, colon))}] =
                    std::string{trim(line.substr(colon + 1))};
            }
            // All three keys must be present. The loop runs over a brace
            // list of three string literals, one key per pass.
            for (const char* key : {"id", "name", "email"}) {
                if (!fields.contains(key)) {
                    throw ParseError{std::string{"missing "} + key};
                }
            }
            // Safe to use fields["id"] here: every key is known to exist.
            Member member{parse_id(fields["id"]), fields["name"], fields["email"]};
            // Drift 1: the empty-name check was never copied, so a member
            // with "name:" and nothing after it is accepted.
            if (member.email.find('@') == std::string::npos) {
                report.rejected.push_back({i + 1, "email has no '@'"});
            } else {
                // Drift 2: there is no directory.contains check before this
                // call. add() throws std::invalid_argument on a duplicate id,
                // and the catch below only catches ParseError, so the
                // exception leaves the function: the import stops halfway,
                // the members before it stay stored, and no report comes back.
                directory.add(std::move(member));  // throws on a duplicate id
                ++report.imported;
            }
        } catch (const ParseError& error) {
            report.rejected.push_back({i + 1, error.what()});
        }
    }
    return report;
}
// [/snippet:before-key-value]

}  // namespace before
