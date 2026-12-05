#include <string>

#include "lld_test.hpp"
#include "record.hpp"

// [snippet:record-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected, and on failure also prints both values, so it
// is used for strings and numbers; lists, which cannot be printed, are
// compared with LLD_CHECK. They come from the site's small test header,
// lld_test.hpp. These tests use storage alone: no domain, no API.

// Writes a record, checks the exact row text, then reads it back and
// checks every field. Proves write_row and read_row agree on the format.
LLD_TEST(a_row_round_trips_through_the_record) {
    // Fields in declaration order: code, title, capacity, seated, waiting.
    const persistence::CourseRecord record{"CS101", "Software Design", 2, {"S1", "S2"}, {"S3"}};
    const std::string row = persistence::write_row(record);
    LLD_CHECK_EQ(row, std::string{"2|CS101|Software Design|2|S1,S2|S3"});
    const auto read = persistence::read_row(row);  // a std::optional<CourseRecord>
    LLD_CHECK(read.has_value());
    // read-> reaches into the optional. If it were empty, this would be
    // undefined behaviour; LLD_CHECK records the failure but does not stop
    // the test, so these lines trust that has_value() was true.
    LLD_CHECK_EQ(read->code, record.code);
    LLD_CHECK_EQ(read->title, record.title);
    LLD_CHECK_EQ(read->capacity, record.capacity);
    LLD_CHECK(read->seated == record.seated && read->waiting == record.waiting);
}

// An old row, five fields and no waitlist, still reads: one seated
// student and an empty waitlist. Proves version 1 rows are not lost.
LLD_TEST(a_version_1_row_reads_with_an_empty_waitlist) {
    const auto read = persistence::read_row("1|CS101|Software Design|2|S1");
    LLD_CHECK(read.has_value());
    // std::size_t{1}, not 1: size() is unsigned, and comparing it with a
    // signed int is a warning that this build treats as an error.
    LLD_CHECK_EQ(read->seated.size(), std::size_t{1});
    LLD_CHECK(read->waiting.empty());
}

// Three rows read_row must refuse with an empty optional: a version it
// does not know, a capacity that is not a number, and a version 2 row
// with only five fields. Proves format errors give no record at all.
LLD_TEST(a_row_in_neither_format_is_refused) {
    LLD_CHECK(!persistence::read_row("3|CS101|Software Design|2||").has_value());  // unknown version
    LLD_CHECK(!persistence::read_row("2|CS101|Software Design|two||").has_value());
    LLD_CHECK(!persistence::read_row("2|CS101|Software Design|2|S1").has_value());  // field missing
}
// [/snippet:record-tests]
