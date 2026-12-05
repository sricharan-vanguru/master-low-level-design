// CPP-11 example: formatters and Report.
//
// Ownership and thread safety: see after.hpp.
#include "after.hpp"

#include <stdexcept>
#include <utility>

namespace lld::composition {

std::string CsvFormatter::begin() const { return "title,days_overdue\n"; }
std::string CsvFormatter::row(const Loan& loan) const {
    return loan.title + ',' + std::to_string(loan.days_overdue) + '\n';
}
std::string CsvFormatter::end() const { return ""; }

std::string HtmlFormatter::begin() const { return "<table>\n"; }
std::string HtmlFormatter::row(const Loan& loan) const {
    return "  <tr><td>" + loan.title + "</td><td>" + std::to_string(loan.days_overdue) +
           "</td></tr>\n";
}
std::string HtmlFormatter::end() const { return "</table>\n"; }

bool is_overdue(const Loan& loan) { return loan.days_overdue > 0; }
bool any_loan(const Loan&) { return true; }

// [snippet:report-impl]
// The member initializer list (after the colon) moves each parameter into
// its member: the formatter's ownership passes to formatter_, and the filter
// is moved rather than copied. The checks then look at the members, because
// the parameters have just been moved from. If a check throws, no Report is
// created, and the members already built are destroyed automatically, so
// the formatter is not leaked.
Report::Report(std::unique_ptr<const Formatter> formatter, LoanFilter filter)
    : formatter_(std::move(formatter)), filter_(std::move(filter)) {
    if (formatter_ == nullptr) throw std::invalid_argument("a report needs a formatter");
    // An empty std::function converts to false, so !filter_ means "holds no
    // callable"; calling an empty one would throw std::bad_function_call.
    if (!filter_) throw std::invalid_argument("a report needs a filter");
}

// The same loop as OverdueReport::render, but each decision goes to a member
// instead of a virtual function of this class.
std::string Report::render(const std::vector<Loan>& loans) const {
    std::string out = formatter_->begin();  // delegate: Report decides the
    for (const Loan& loan : loans) {        // structure, the formatter the format
        // filter_(loan) calls whatever callable the filter holds, for example
        // is_overdue, and gets back true or false.
        if (filter_(loan)) out += formatter_->row(loan);
    }
    return out + formatter_->end();
}
// [/snippet:report-impl]

}  // namespace lld::composition
