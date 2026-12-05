#include "split.hpp"

#include <lld_test.hpp>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using money::Cents;
using money::split;
using money::split_equally;

namespace {

std::string show(const std::vector<Cents>& parts) {
    std::ostringstream out;
    out << '{';
    for (std::size_t i = 0; i < parts.size(); ++i) out << (i == 0 ? "" : ", ") << parts[i];
    out << '}';
    return out.str();
}

}  // namespace

// [snippet:table]
// One row per case: the reason it is here, the input, and the answer
// worked out by hand. A new case is one new line.
// LLD_TEST(name) defines one test, and the site's small test header,
// lld_test.hpp, runs every test it defines. This test checks each row of
// the table with one loop instead of one test per case.
LLD_TEST(split_gives_the_expected_parts_for_each_row) {
    // The shape of one row, declared inside the test because nothing else
    // needs it. `why` points to a plain C string literal, printed on failure.
    struct Row {
        const char* why;
        Cents total;
        std::vector<int> weights;
        std::vector<Cents> expected;
    };
    // Each brace list fills one Row in order: why, total, weights, expected.
    // For example, 100 cents by weights {1, 2}: the exact shares are 33.33...
    // and 66.66..., so both round down to 33 and 66, and the cent left over
    // goes to the second part, which lost more (0.66... against 0.33...).
    const std::vector<Row> rows{
        {"divides exactly", 300, {1, 1, 1}, {100, 100, 100}},
        {"one cent over: to the first", 100, {1, 1, 1}, {34, 33, 33}},
        {"two cents over: to the first two", 101, {1, 1, 1}, {34, 34, 33}},
        {"fewer cents than people", 2, {1, 1, 1, 1}, {1, 1, 0, 0}},
        {"nothing to split", 0, {1, 2}, {0, 0}},
        {"one person gets it all", 999, {7}, {999}},
        {"proportional, exact", 100, {1, 1, 2}, {25, 25, 50}},
        {"extra cent to the larger remainder", 100, {1, 2}, {33, 67}},
        {"a zero weight gets nothing", 50, {0, 1, 0}, {0, 50, 0}},
        {"tied remainders: to the earliest", 2, {1, 3}, {1, 1}},
        {"same weights, other order", 2, {3, 1}, {2, 0}},
        {"largest allowed numbers", money::max_total, {money::max_weight, money::max_weight},
         {money::max_total / 2, money::max_total / 2}},
    };
    // Run every row. A wrong row is reported and the loop goes on, so one
    // failure does not hide the others.
    for (const Row& row : rows) {
        const std::vector<Cents> actual = split(row.total, row.weights);
        // Two vectors are == when they have the same size and the same
        // elements in the same order.
        if (actual != row.expected) {
            // report_failure is what the LLD_CHECK macros call underneath; it is
            // called directly here so the message can say which row failed
            // and show both answers. show() prints a vector as {1, 2, 3}.
            // __FILE__ and __LINE__ are the file name and line number.
            ::lld::test::report_failure(__FILE__, __LINE__,
                                        std::string(row.why) + ": got " + show(actual) +
                                            ", expected " + show(row.expected));
        }
    }
}
// [/snippet:table]

// [snippet:error-table]
// Every refused input that throws std::invalid_argument is one row of a
// second table; the two too-large cases and split_equally are plain checks.
LLD_TEST(split_refuses_each_kind_of_bad_input) {
    // No `expected` column: the expected answer for every row is "throws".
    struct Row {
        const char* why;
        Cents total;
        std::vector<int> weights;
    };
    const std::vector<Row> invalid{
        {"no weights", 100, {}},
        {"negative total", -1, {1}},
        {"negative weight", 100, {1, -1}},
        {"every weight zero", 100, {0, 0}},
    };
    for (const Row& row : invalid) {
        try {
            // split is [[nodiscard]]; static_cast<void> throws the result away
            // on purpose. If split throws, the next line is skipped.
            static_cast<void>(split(row.total, row.weights));
            // Reached only if split returned normally: that is the failure.
            ::lld::test::report_failure(__FILE__, __LINE__, std::string(row.why) + ": no throw");
        } catch (const std::invalid_argument&) {
            // The expected exception: the row passes, nothing to do. Any
            // other exception escapes, and the test runner reports it as a failure.
        }
    }
    // LLD_CHECK_THROWS(expression, type) fails unless the expression throws
    // that type. {1} and {money::max_weight + 1} become the weights vector.
    LLD_CHECK_THROWS(split(money::max_total + 1, {1}), std::out_of_range);
    LLD_CHECK_THROWS(split(100, {money::max_weight + 1}), std::out_of_range);
    LLD_CHECK_THROWS(split_equally(100, 0), std::invalid_argument);
}
// [/snippet:error-table]

LLD_TEST(split_equally_is_split_with_equal_weights) {
    const std::vector<Cents> expected{4, 3, 3};
    LLD_CHECK(split_equally(10, 3) == expected);
}
