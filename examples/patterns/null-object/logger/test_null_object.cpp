#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "customers.hpp"
#include "import.hpp"
#include "lld_test.hpp"
#include "logger.hpp"

namespace {

CustomerDirectory two_customers() {
    CustomerDirectory customers;
    customers.add({"ana", "Ana", 10});
    customers.add({"raj", "Raj", 0});
    return customers;
}

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false. LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and prints both values when they differ, so it
// is used for values that can be printed (numbers, strings). Vectors
// cannot be printed, so they are compared with LLD_CHECK, and the extra
// parentheses in LLD_CHECK((...)) keep any comma inside the expression
// from being read as a second macro argument. LLD_CHECK_THROWS(expr,
// type) fails unless the expression throws that type of exception. All
// four come from the site's small test header, lld_test.hpp.
// two_customers() is a helper above that returns a directory holding
// "ana" (10 percent off) and "raj" (no discount).

// The heart of the Null Object's correctness: the same input gives the
// same orders and the same count of skipped lines whether the messages
// are kept (MemoryLogger) or thrown away (NullLogger).
// The seven lines: two good ones, then an unknown id ("bo"), an amount
// with a stray letter ("12x"), a line with no comma ("ana"), a line with
// no customer before the comma (",5"), and an amount of 0 ("raj,0").
LLD_TEST(the_null_logger_changes_nothing_but_the_messages) {
    const CustomerDirectory customers = two_customers();
    const std::vector<std::string> lines{"ana,2000", "bo,1500", "raj,12x", "raj,999", "ana", ",5", "raj,0"};
    MemoryLogger kept;
    NullLogger quiet;
    const ImportResult logged = import_orders(lines, customers, kept);
    const ImportResult unlogged = import_orders(lines, customers, quiet);
    LLD_CHECK((logged.orders == unlogged.orders));
    LLD_CHECK_EQ(logged.skipped, unlogged.skipped);
    // ana's 2000 less 10 percent is 1800; raj has no discount, so 999 stays 999.
    LLD_CHECK((logged.orders == std::vector<Order>{{"ana", 1800}, {"raj", 999}}));
    LLD_CHECK_EQ(logged.skipped, 5);
    LLD_CHECK_EQ(kept.messages().size(), std::size_t{6});  // five reasons and a summary
    LLD_CHECK_EQ(kept.messages().back(), std::string{"imported 2, skipped 5"});
}

// The pointer version (namespace before) must agree with the Null Object
// version, both when it is given a logger and when it is given nullptr.
// "raj,10000001" is one cent over the 10'000'000 limit and is refused;
// "raj,10000000" is exactly at the limit and is accepted.
LLD_TEST(the_null_check_version_gives_the_same_result) {
    const CustomerDirectory customers = two_customers();
    const std::vector<std::string> lines{"ana,2000", "bo,1500", "raj,10000001", "raj,10000000"};
    MemoryLogger a;
    MemoryLogger b;
    const ImportResult with_object = import_orders(lines, customers, a);
    const ImportResult with_pointer = before::import_orders(lines, customers, &b);
    const ImportResult with_null = before::import_orders(lines, customers, nullptr);
    LLD_CHECK((with_object.orders == with_pointer.orders));
    LLD_CHECK((with_object.orders == with_null.orders));
    LLD_CHECK((a.messages() == b.messages()));
    // messages()[0] is line 2's unknown customer; [1] is line 3's amount.
    LLD_CHECK_EQ(a.messages()[1], std::string{"line 3: bad amount \"10000001\""});
}

// A StreamLogger can write to any std::ostream. A std::ostringstream
// collects the output in memory, so the test can read it back with str().
LLD_TEST(a_stream_logger_writes_one_line_per_message) {
    std::ostringstream out;
    StreamLogger logger{out, "> "};
    logger.log("one");
    logger.log("two");
    LLD_CHECK_EQ(out.str(), std::string{"> one\n> two\n"});
}

// The lookup reports absence honestly, and add refuses bad customers.
LLD_TEST(find_returns_nothing_for_an_unknown_id) {
    const CustomerDirectory customers = two_customers();
    // Comparing an optional with a Customer is true only if the optional
    // holds a Customer equal to it.
    LLD_CHECK((customers.find("ana") == Customer{"ana", "Ana", 10}));
    LLD_CHECK(!customers.find("bo"));  // an empty optional: no such customer
    CustomerDirectory more;
    LLD_CHECK_THROWS(more.add({"", "No id", 0}), std::invalid_argument);
    LLD_CHECK_THROWS(more.add({"x", "X", 101}), std::invalid_argument);
    more.add({"x", "X", 0});  // a valid customer, so the next add repeats its id
    LLD_CHECK_THROWS(more.add({"x", "Again", 0}), std::invalid_argument);
}
// [/snippet:tests]

// [snippet:flawed-tests]
// This test records what the flawed design does, not what it should do.
// It passes, and that is the problem: each check below confirms a way
// the null customer hides the unknown id "bo". (LLD_TEST, LLD_CHECK, and
// LLD_CHECK_EQ are the test macros from lld_test.hpp; two_customers()
// returns a directory with "ana" and "raj" only.)
LLD_TEST(a_null_customer_hides_the_unknown_id) {
    const CustomerDirectory customers = two_customers();
    // Looks like a customer with no discount; nothing says the id was wrong.
    LLD_CHECK_EQ(flawed::find_or_unknown(customers, "bo").name, std::string{"(unknown)"});

    MemoryLogger log;
    const ImportResult result = flawed::import_orders({"ana,2000", "bo,1500"}, customers, log);
    LLD_CHECK_EQ(result.skipped, 0);  // "bo,1500" was not refused
    LLD_CHECK((result.orders.back() == Order{"", 1500}));  // an order for nobody, at full price
    LLD_CHECK_EQ(log.messages().size(), std::size_t{1});  // only the summary
}
// [/snippet:flawed-tests]
