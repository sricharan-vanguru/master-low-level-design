#include <climits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cell.hpp"
#include "lld_test.hpp"
#include "raii.hpp"
#include "row_format.hpp"
#include "table.hpp"

// [snippet:tests]
// static_assert checks a condition while the program is compiled: if it is
// false, the build fails. Here it proves the concepts accept and refuse the
// right types, before any test runs.
static_assert(CellValue<Money> && CellValue<Label>);
static_assert(!CellValue<int>);  // no to_text(int)
static_assert(RowFormat<CsvFormat> && RowFormat<PlainFormat>);
static_assert(!RowFormat<int>);

// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, printing both values, unless actual == expected.
// LLD_CHECK_THROWS(expr, type) fails unless the expression throws that
// type of exception. They come from the site's small test header,
// lld_test.hpp.

// The edges of formatting: fewer than 10 cents needs a leading zero,
// negative amounts get a "-", and INT_MIN (the most negative int,
// -2147483648 cents where int is 32 bits, as the expected text assumes)
// does not overflow when made positive. Percent shows "+" only above 0.
LLD_TEST(values_format_as_text) {
    LLD_CHECK_EQ(to_text(Money{2499}), std::string{"24.99"});
    LLD_CHECK_EQ(to_text(Money{5}), std::string{"0.05"});
    LLD_CHECK_EQ(to_text(Money{-50}), std::string{"-0.50"});
    LLD_CHECK_EQ(to_text(Money{INT_MIN}), std::string{"-21474836.48"});
    LLD_CHECK_EQ(to_text(Percent{5}), std::string{"+5%"});
    LLD_CHECK_EQ(to_text(Percent{0}), std::string{"0%"});
    LLD_CHECK_EQ(to_text(Percent{-10}), std::string{"-10%"});
}

// A Cell copies like a value: changing the copy never changes the original,
// even when the copy is given a value of a different type.
LLD_TEST(a_cell_is_a_value_that_copies_deeply) {
    Cell a = Label{"kettle"};
    Cell b = a;     // `b` gets its own Label, cloned from the one in `a`
    b = Money{100};  // `b` now holds a Money; `a` still holds its Label
    LLD_CHECK_EQ(a.text(), std::string{"kettle"});
    LLD_CHECK_EQ(b.text(), std::string{"1.00"});
    a = b;  // copy assignment between different stored types
    LLD_CHECK_EQ(a.text(), std::string{"1.00"});
    const Cell& same = a;
    a = same;  // assigning a cell to itself keeps its value
    LLD_CHECK_EQ(a.text(), std::string{"1.00"});
    Cell moved = std::move(a);  // takes the pointer from `a`, which is now empty
    LLD_CHECK_EQ(moved.text(), std::string{"1.00"});
    a = Percent{1};  // a moved-from cell can be assigned to again
    LLD_CHECK_EQ(a.text(), std::string{"+1%"});
}

// CsvFormat::field adds quotes only around a field that holds a comma, a
// quote, or a line break, and doubles each quote inside. In the literals,
// \" stands for one quote character, so for the input `say "hi"` the
// expected text is `"say ""hi"""`: inner quotes doubled, then the whole
// field wrapped in quotes.
LLD_TEST(the_csv_policy_quotes_only_when_needed) {
    LLD_CHECK_EQ(CsvFormat::field("plain"), std::string{"plain"});
    LLD_CHECK_EQ(CsvFormat::field("a,b"), std::string{"\"a,b\""});
    LLD_CHECK_EQ(CsvFormat::field("say \"hi\""), std::string{"\"say \"\"hi\"\"\""});
    LLD_CHECK_EQ(CsvFormat::field("two\nlines"), std::string{"\"two\nlines\""});
    LLD_CHECK_EQ(CsvFormat::field(""), std::string{});

    const std::vector<Cell> row{Label{"lamp, desk"}, Money{1250}};
    RowWriter<CsvFormat> csv;
    RowWriter<PlainFormat> plain;
    csv.add(row);
    plain.add(row);
    LLD_CHECK_EQ(csv.text(), std::string{"\"lamp, desk\",12.50\n"});
    LLD_CHECK_EQ(plain.text(), std::string{"lamp, desk | 12.50\n"});
}

// Column widths: column 0 is as wide as "cccc" (4) and column 1 as "bbb"
// (3). Each entry except the last in a row is padded to its column's
// width plus 2 spaces, so "a" is followed by (4 - 1) + 2 = 5 spaces and
// "cccc" by (4 - 4) + 2 = 2. A one-column row and an empty row are both refused.
LLD_TEST(the_table_aligns_columns_and_checks_row_sizes) {
    TableFormatter table;
    LLD_CHECK_EQ(table.render(), std::string{});
    table.add_row({"a", "bbb"});
    table.add_row({"cccc", "d"});
    LLD_CHECK_EQ(table.render(), std::string{"a     bbb\ncccc  d\n"});
    LLD_CHECK_THROWS(table.add_row({"only one"}), std::invalid_argument);
    LLD_CHECK_THROWS(table.add_row({}), std::invalid_argument);

    TableFormatter moved = std::move(table);  // the Impl moves; nothing is copied
    LLD_CHECK_EQ(moved.render(), std::string{"a     bbb\ncccc  d\n"});
}

// The file starts empty, writing an empty string changes nothing, a write
// after a read still appends at the end, and moving the TempFile moves the
// one open file to the new object. The file is closed once, when the
// moved-to object `moved` is destroyed at the end of the test.
LLD_TEST(a_temp_file_reads_back_what_was_written) {
    TempFile file;
    LLD_CHECK_EQ(file.read_all(), std::string{});
    file.write("one\n");
    file.write("");
    LLD_CHECK_EQ(file.read_all(), std::string{"one\n"});
    file.write("two\n");  // after reading, writes still append
    LLD_CHECK_EQ(file.read_all(), std::string{"one\ntwo\n"});

    TempFile moved = std::move(file);  // the handle moves; the file stays open once
    LLD_CHECK_EQ(moved.read_all(), std::string{"one\ntwo\n"});
}
// [/snippet:tests]
