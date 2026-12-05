#include "record.hpp"

#include <charconv>

namespace persistence {

namespace {

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const std::size_t end = text.find(separator);
        parts.push_back(text.substr(0, end));
        if (end == std::string_view::npos) return parts;
        text.remove_prefix(end + 1);
    }
}

std::vector<std::string> list(std::string_view text) {
    std::vector<std::string> items;
    if (text.empty()) return items;
    for (const std::string_view item : split(text, ',')) items.emplace_back(item);
    return items;
}

std::string joined(const std::vector<std::string>& items) {
    std::string text;
    for (const std::string& item : items) text += (text.empty() ? "" : ",") + item;
    return text;
}

}  // namespace

std::string write_row(const CourseRecord& record) {
    return std::to_string(CourseRecord::current_version) + '|' + record.code + '|' + record.title +
           '|' + std::to_string(record.capacity) + '|' + joined(record.seated) + '|' +
           joined(record.waiting);
}

// [snippet:read-row]
// Turns one stored row into a CourseRecord, or gives std::nullopt when
// the row is in neither known format. It checks shape only: how many
// fields, which version, and that the capacity is a number. It never
// throws for a bad row.
std::optional<CourseRecord> read_row(std::string_view row) {
    // split (a helper above) cuts the row at every '|'. The pieces are
    // string_views: windows onto the caller's row text, not copies, so
    // they are only used inside this function, while the row still exists.
    // "1|CS101|Software Design|2|S1" gives five pieces, and a trailing '|'
    // gives an empty last piece, so "...|S1|" has one more field.
    const std::vector<std::string_view> fields = split(row, '|');
    // The version is the first field, and the field count must match it.
    // Version 1 rows were written before waitlists, so they have 5 fields.
    const bool version_1 = fields.size() == 5 && fields[0] == "1";
    const bool version_2 = fields.size() == 6 && fields[0] == "2";
    if (!version_1 && !version_2) return std::nullopt;  // such as "3|..." or a missing field

    CourseRecord record;
    // std::string{view} copies the text out of the row, so the record owns
    // its own strings and stays valid after the row is gone.
    record.code = std::string{fields[1]};
    record.title = std::string{fields[2]};
    const std::string_view capacity = fields[3];
    // std::from_chars reads a number from the characters [first, last) into
    // record.capacity. It does not throw: it returns a pointer to the first
    // character it did not use, and an error code. `const auto [end, error]`
    // unpacks those two results into two names (a structured binding).
    const auto [end, error] =
        std::from_chars(capacity.data(), capacity.data() + capacity.size(), record.capacity);
    // Refuse "two" (no number at all: error is set) and "2x" (a number with
    // something left over: end stops at the 'x', short of the end). The
    // default std::errc{} means "no error". A negative number such as "-1"
    // is a number, so it passes here; to_domain refuses it later.
    if (error != std::errc{} || end != capacity.data() + capacity.size()) return std::nullopt;
    // list (a helper above) splits a field at ',' into owned strings; an
    // empty field gives an empty list rather than one empty id.
    record.seated = list(fields[4]);
    if (version_2) record.waiting = list(fields[5]);  // version 1 had no waitlist
    // For version 1, record.waiting is left as it was made: empty. So the
    // rest of the program never needs to know that version 1 existed.
    return record;
}
// [/snippet:read-row]

}  // namespace persistence
