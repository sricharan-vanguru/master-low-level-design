#include "formats.hpp"

#include <functional>
#include <map>
#include <string>

#include "text.hpp"

// [snippet:csv-impl]
// Step 1 for CSV: one record per line. The views point into `text`, as
// run() requires. Text that ends in '\n' gives one last empty record,
// which run() skips as blank.
std::vector<std::string_view> CsvImporter::split_records(std::string_view text) const {
    return split(text, '\n');
}

// Step 2 for CSV: only the very first record can be the header line.
bool CsvImporter::is_header(std::size_t index, std::string_view record) const {
    return index == 0 && record.starts_with("id,");
}

// Step 3 for CSV: "7, Ann Bo , ann@example.com" becomes Member{7, "Ann Bo",
// "ann@example.com"}; spaces around each field are trimmed.
// Throws ParseError if there are not exactly 3 fields, or (from parse_id)
// if the id is not a positive whole number. It does not check the name or
// email: run() does that for every format.
Member CsvImporter::parse_record(std::string_view record) const {
    const std::vector<std::string_view> fields = split(record, ',');
    if (fields.size() != 3) {
        throw ParseError{"expected 3 fields, found " + std::to_string(fields.size())};
    }
    // `return {...}` builds the Member from the braces; the return type
    // says which type to build. std::string{...} copies each view, so the
    // Member owns its text.
    return {parse_id(trim(fields[0])), std::string{trim(fields[1])},
            std::string{trim(fields[2])}};
}
// [/snippet:csv-impl]

// [snippet:key-value-impl]
// Step 1 for key-value text: one record per block of non-blank lines.
std::vector<std::string_view> KeyValueImporter::split_records(std::string_view text) const {
    return split_blocks(text);
}

// Step 3 for key-value text: reads every "key: value" line of the block
// into a map, then builds the Member from the three keys it needs.
// Throws ParseError if a line has no ':', if id, name, or email is
// missing, or (from parse_id) if the id is not a positive whole number.
// Keys it does not know are read and then ignored.
Member KeyValueImporter::parse_record(std::string_view record) const {
    // Key to value for this one block. std::less<> lets fields.contains
    // look up a plain "id" without first building a std::string from it.
    std::map<std::string, std::string, std::less<>> fields;
    for (const std::string_view line : split(record, '\n')) {
        // npos means "not found": this line has no ':' at all.
        const std::size_t colon = line.find(':');
        if (colon == std::string_view::npos) {
            throw ParseError{"expected 'key: value'"};
        }
        // substr(0, colon) is the text before the colon (the key);
        // substr(colon + 1) is everything after it (the value). Both are
        // trimmed and copied into owned strings. fields[key] adds the key if
        // it is new; if a key appears twice, the last value wins.
        fields[std::string{trim(line.substr(0, colon))}] =
            std::string{trim(line.substr(colon + 1))};
    }
    // The loop walks a brace list of three keys, one per pass.
    for (const char* key : {"id", "name", "email"}) {
        if (!fields.contains(key)) {
            throw ParseError{std::string{"missing "} + key};
        }
    }
    // All three keys are known to exist, so fields["..."] only reads here.
    // The strings are copied into the Member.
    return {parse_id(fields["id"]), fields["name"], fields["email"]};
}
// [/snippet:key-value-impl]
