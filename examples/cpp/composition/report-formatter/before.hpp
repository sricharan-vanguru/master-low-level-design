// CPP-11 example, BEFORE: reports built by inheriting from a base class to
// reuse its rendering loop. Each subclass fixes both the format and the
// selection of loans, so every new combination needs a new class.
//
// Ownership: each report owns a copy of its loans. Thread safety: none
// needed; render() is const and the reports hold no mutable state.
#pragma once

#include "loan.hpp"

#include <string>
#include <utility>
#include <vector>

namespace lld::composition::before {

// [snippet:before]
// The base class every report derives from. It owns the loans and the loop
// that turns them into text (render), and leaves four steps to subclasses:
// include (which loans), begin, row, and end (how they are written). Only
// row has no default, so the class is abstract.
class OverdueReport {
public:
    // Takes the loans by value and moves them into loans_, so the report
    // keeps its own copy and the caller can still std::move a vector in to
    // avoid copying it.
    explicit OverdueReport(std::vector<Loan> loans) : loans_(std::move(loans)) {}
    virtual ~OverdueReport() = default;

    // The reused part: subclasses customize the steps below.
    // Each call to begin, include, row, and end is virtual, so it runs the
    // subclass's version if there is one. Example: a CsvOverdueReport with
    // one loan {"Emma", 3} returns "title,days_overdue\nEmma,3\n".
    [[nodiscard]] std::string render() const {
        std::string out = begin();
        for (const Loan& loan : loans_) {
            if (include(loan)) out += row(loan);  // += appends to out
        }
        return out + end();
    }

protected:
    // The steps. Protected: subclasses may override them, outside code
    // cannot call them. A subclass must know that render calls begin once,
    // then row only for loans that include accepts, then end once; nothing
    // in these signatures says so.
    // By default only loans more than 0 days late are included.
    [[nodiscard]] virtual bool include(const Loan& loan) const { return loan.days_overdue > 0; }
    [[nodiscard]] virtual std::string begin() const { return ""; }
    [[nodiscard]] virtual std::string row(const Loan& loan) const = 0;
    [[nodiscard]] virtual std::string end() const { return ""; }

    // Copies and moves are protected, as for Notifier in the previous
    // lesson, so a report cannot be sliced into an OverdueReport.
    OverdueReport(const OverdueReport&) = default;
    OverdueReport& operator=(const OverdueReport&) = default;
    OverdueReport(OverdueReport&&) = default;
    OverdueReport& operator=(OverdueReport&&) = default;

private:
    std::vector<Loan> loans_;
};

// Overdue loans as CSV: a header line, then "title,days" per loan.
class CsvOverdueReport : public OverdueReport {
public:
    // Inherits the base constructor, so CsvOverdueReport(loans) works
    // without writing it again.
    using OverdueReport::OverdueReport;

protected:
    std::string begin() const override { return "title,days_overdue\n"; }
    // std::to_string turns the int into text, such as 3 into "3".
    std::string row(const Loan& loan) const override {
        return loan.title + ',' + std::to_string(loan.days_overdue) + '\n';
    }
};

// Overdue loans as an HTML table: one <tr> row per loan.
class HtmlOverdueReport : public OverdueReport {
public:
    using OverdueReport::OverdueReport;

protected:
    std::string begin() const override { return "<table>\n"; }
    std::string row(const Loan& loan) const override {
        return "  <tr><td>" + loan.title + "</td><td>" + std::to_string(loan.days_overdue) +
               "</td></tr>\n";
    }
    std::string end() const override { return "</table>\n"; }
};

// A later request, "all loans as CSV", reused CsvOverdueReport by deriving
// from it again. An "all loans as HTML" report would need a fourth class.
class CsvAllLoansReport : public CsvOverdueReport {
public:
    using CsvOverdueReport::CsvOverdueReport;

protected:
    // Overrides only the selection: every loan, overdue or not. It inherits
    // CSV's begin and row, and the base's empty end.
    bool include(const Loan&) const override { return true; }
};
// [/snippet:before]

}  // namespace lld::composition::before
