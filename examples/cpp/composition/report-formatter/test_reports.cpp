// CPP-11 tests: the composed design produces exactly what the inheritance
// design did (so the refactoring changed structure, not behaviour), and
// supports combinations the old design had no class for.
#include "after.hpp"
#include "before.hpp"

#include <lld_test.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using lld::composition::any_loan;
using lld::composition::CsvFormatter;
using lld::composition::Formatter;
using lld::composition::HtmlFormatter;
using lld::composition::is_overdue;
using lld::composition::Loan;
using lld::composition::Report;

namespace {

const std::vector<Loan> loans{{"Middlemarch", 3}, {"Emma", 0}, {"Ivanhoe", 12}};

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one if
// the two differ and prints both; LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp. `loans` is the same three loans
// as in main: Middlemarch 3, Emma 0, Ivanhoe 12 days overdue.

// The refactoring check: for each report the old hierarchy could make, the
// new design, given the matching formatter and filter, must produce exactly
// the same string, character for character.
LLD_TEST(composed_reports_match_the_old_hierarchy) {
    // A namespace alias: old:: is a short name for lld::composition::before.
    namespace old = lld::composition::before;
    LLD_CHECK_EQ(Report(std::make_unique<CsvFormatter>(), is_overdue).render(loans),
                 old::CsvOverdueReport(loans).render());
    LLD_CHECK_EQ(Report(std::make_unique<HtmlFormatter>(), is_overdue).render(loans),
                 old::HtmlOverdueReport(loans).render());
    LLD_CHECK_EQ(Report(std::make_unique<CsvFormatter>(), any_loan).render(loans),
                 old::CsvAllLoansReport(loans).render());
}

// "All loans as HTML" had no class in the old design. Here it is one line;
// Emma (0 days) appearing proves the any_loan filter was used.
LLD_TEST(a_new_combination_needs_no_new_class) {
    const std::string html_all = Report(std::make_unique<HtmlFormatter>(), any_loan).render(loans);
    LLD_CHECK(html_all.find("<td>Emma</td>") != std::string::npos);
}

// The constructor enforces the invariant: a null formatter, or a nullptr
// filter (which makes an empty std::function), throws.
LLD_TEST(a_report_rejects_missing_parts) {
    LLD_CHECK_THROWS(Report(nullptr, is_overdue), std::invalid_argument);
    LLD_CHECK_THROWS(Report(std::make_unique<CsvFormatter>(), nullptr), std::invalid_argument);
}
// [/snippet:tests]
