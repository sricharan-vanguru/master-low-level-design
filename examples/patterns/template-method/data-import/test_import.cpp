#include <stdexcept>
#include <string_view>

#include "before.hpp"
#include "formats.hpp"
#include "lld_test.hpp"
#include "member.hpp"
#include "text.hpp"

namespace {
constexpr std::string_view duplicate_blocks =
    "id: 5\nname: Dana Fox\nemail: dana@example.com\n"
    "\n"
    "id: 5\nname: Dana Twin\nemail: twin@example.com\n"
    "\n"
    "id: 7\nname: Fay Lum\nemail: fay@example.com\n";
}  // namespace

// [snippet:before-tests]
// Pins the drift between the two copied functions.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) fails unless
// the two are equal. LLD_CHECK_THROWS(expression, type) fails unless the
// expression throws that type of exception. They come from the site's
// small test header, lld_test.hpp. `std::size_t{1}` writes 1 with the same
// type that size() returns, so the two sides compare without a warning.
//
// duplicate_blocks, defined at the top of this file, holds three blocks:
// Dana Fox (id 5), Dana Twin (id 5 again), and Fay Lum (id 7).
//
// Proves drift 2: the duplicate makes add() throw out of the function, so
// Dana Fox is stored, and Fay Lum, after the duplicate, never is.
LLD_TEST(before_the_key_value_import_stops_halfway_on_a_duplicate_id) {
    MemberDirectory directory;
    LLD_CHECK_THROWS(before::import_key_value(duplicate_blocks, directory),
                     std::invalid_argument);
    LLD_CHECK_EQ(directory.size(), std::size_t{1});  // Fay was never imported
}

// Proves drift 1: "name:" with nothing after it gives an empty name, and
// the key-value copy stores the member anyway.
LLD_TEST(before_the_key_value_import_accepts_an_empty_name) {
    MemberDirectory directory;
    const ImportReport report =
        before::import_key_value("id: 8\nname:\nemail: x@example.com\n", directory);
    LLD_CHECK_EQ(report.imported, 1);  // the CSV import would refuse this
}
// [/snippet:before-tests]

// [snippet:tests]
// The same two inputs that broke the copied function, now run through the
// template method. The duplicate is rejected and the import goes on, and
// the empty name is refused, because both formats share run()'s checks.
// KeyValueImporter{} makes a temporary importer just for this one call.
LLD_TEST(every_format_gets_the_same_checks) {
    MemberDirectory directory;
    const ImportReport report = KeyValueImporter{}.run(duplicate_blocks, directory);
    LLD_CHECK_EQ(report.imported, 2);  // Dana Fox and Fay Lum
    LLD_CHECK_EQ(report.rejected.size(), std::size_t{1});
    LLD_CHECK(report.rejected[0].reason == "duplicate id 5");

    // Same directory, now holding ids 5 and 7; id 8 has an empty name.
    const ImportReport empty_name =
        KeyValueImporter{}.run("id: 8\nname:\nemail: x@example.com\n", directory);
    LLD_CHECK_EQ(empty_name.imported, 0);
    LLD_CHECK(empty_name.rejected[0].reason == "name is empty");
}

// The hook is_header only says yes for record index 0. The same text on
// the third line is read as a member, and its id "id" is not a number,
// so it is rejected as record 3.
LLD_TEST(the_csv_header_is_skipped_only_on_the_first_line) {
    MemberDirectory directory;
    const ImportReport report =
        CsvImporter{}.run("id,name,email\n1,Kim,kim@example.com\nid,name,email\n", directory);
    LLD_CHECK_EQ(report.imported, 1);
    LLD_CHECK_EQ(report.rejected.size(), std::size_t{1});
    LLD_CHECK_EQ(report.rejected[0].record, std::size_t{3});
}

// A ParseError from parse_record is caught by run(): the bad record is
// reported and the next one is still imported. Checked for a bad CSV id,
// and for a key-value line with no ':'.
LLD_TEST(a_record_that_cannot_be_read_is_reported_and_the_rest_imported) {
    MemberDirectory directory;
    const ImportReport report =
        CsvImporter{}.run("x,Kim,kim@example.com\n2,Sam,sam@example.com\n", directory);
    LLD_CHECK_EQ(report.imported, 1);
    LLD_CHECK(report.rejected[0].reason == "id 'x' is not a positive number");

    const ImportReport blocks = KeyValueImporter{}.run("id 9\n", directory);
    LLD_CHECK(blocks.rejected[0].reason == "expected 'key: value'");
}

// Blank records are skipped, not rejected: the CSV text still imports its
// one member, and text with only newlines gives no blocks at all.
LLD_TEST(blank_lines_and_blank_blocks_are_ignored) {
    MemberDirectory directory;
    LLD_CHECK_EQ(CsvImporter{}.run("\n\n1,Kim,kim@example.com\n\n", directory).imported, 1);
    LLD_CHECK_EQ(KeyValueImporter{}.run("\n\n\n", directory).rejected.size(), std::size_t{0});
}

// The helper on its own: two blank lines in a row still make one break,
// and the lines of a block stay joined by their '\n'.
LLD_TEST(split_blocks_keeps_each_group_of_lines_together) {
    const auto blocks = split_blocks("a\nb\n\n\nc\n");
    LLD_CHECK_EQ(blocks.size(), std::size_t{2});
    LLD_CHECK(blocks[0] == "a\nb");
    LLD_CHECK(blocks[1] == "c");
}
// [/snippet:tests]
