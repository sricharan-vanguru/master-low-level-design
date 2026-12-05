// CPP-11 example: two formatters and two filters give four reports, with no
// class written per combination.
//
// Ownership: main owns the loans and the reports.
// Thread safety: single-threaded.
#include "after.hpp"

#include <iostream>
#include <memory>
#include <vector>

using lld::composition::any_loan;
using lld::composition::CsvFormatter;
using lld::composition::HtmlFormatter;
using lld::composition::is_overdue;
using lld::composition::Loan;
using lld::composition::Report;

int main() {
    // [snippet:usage]
    // Three loans, each {title, days_overdue}. Emma is not overdue.
    const std::vector<Loan> loans{{"Middlemarch", 3}, {"Emma", 0}, {"Ivanhoe", 12}};

    // Each report is built from a formatter and a filter. make_unique creates
    // the formatter and hands its ownership to the report. Passing the name
    // is_overdue (no brackets) passes the function itself, which the
    // LoanFilter parameter stores.
    const Report overdue_csv(std::make_unique<CsvFormatter>(), is_overdue);
    const Report all_html(std::make_unique<HtmlFormatter>(), any_loan);
    // A filter needs no named function: here, loans more than a week overdue.
    // The lambda captures nothing (empty []), takes a loan, returns a bool.
    const Report long_overdue_csv(std::make_unique<CsvFormatter>(),
                                  [](const Loan& loan) { return loan.days_overdue > 7; });

    // Expected: CSV with Middlemarch and Ivanhoe; an HTML table with all
    // three; CSV with only Ivanhoe (12 > 7).

    std::cout << overdue_csv.render(loans) << '\n'
              << all_html.render(loans) << '\n'
              << long_overdue_csv.render(loans);
    // [/snippet:usage]
}
