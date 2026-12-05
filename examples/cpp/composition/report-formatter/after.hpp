// CPP-11 example, AFTER: a Report is composed of a Formatter (how to write
// rows) and a filter (which loans to include). Any formatter combines with
// any filter, and neither knows about the other.
//
// Ownership: Report owns its formatter through std::unique_ptr and its
// filter by value; render() reads loans the caller owns.
// Thread safety: render() is const and the formatters are stateless, so one
// Report may be rendered from several threads at once.
#pragma once

#include "loan.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace lld::composition {

// [snippet:formatter]
// Interface: how one report is written. Stateless. A report calls begin()
// once, then row() once per included loan, then end() once.
// It knows nothing about which loans are chosen: that is the filter's job.
// Built like Notifier in the previous lesson: pure virtual functions, a
// virtual destructor, and protected copies and moves so it cannot be sliced.
class Formatter {
public:
    virtual ~Formatter() = default;
    [[nodiscard]] virtual std::string begin() const = 0;
    [[nodiscard]] virtual std::string row(const Loan& loan) const = 0;
    [[nodiscard]] virtual std::string end() const = 0;

protected:
    Formatter() = default;
    Formatter(const Formatter&) = default;
    Formatter& operator=(const Formatter&) = default;
    Formatter(Formatter&&) = default;
    Formatter& operator=(Formatter&&) = default;
};

// The two formats. Each only declares the three steps here; the bodies are
// in after.cpp. Example rows: CSV writes "Emma,3", HTML writes
// "  <tr><td>Emma</td><td>3</td></tr>". final: nothing derives from them.
class CsvFormatter final : public Formatter {
public:
    std::string begin() const override;
    std::string row(const Loan& loan) const override;
    std::string end() const override;
};

class HtmlFormatter final : public Formatter {
public:
    std::string begin() const override;
    std::string row(const Loan& loan) const override;
    std::string end() const override;
};
// [/snippet:formatter]

// [snippet:report]
// Which loans a report includes.
// `using X = ...;` gives a type a shorter name. std::function<bool(const
// Loan&)> is a box that can hold any callable (a plain function, a lambda)
// that takes a const Loan& and returns bool. A default-made one is empty
// and holds nothing.
using LoanFilter = std::function<bool(const Loan&)>;
// Two ready-made filters. is_overdue: more than 0 days late. any_loan:
// always true, so every loan is included.
[[nodiscard]] bool is_overdue(const Loan& loan);
[[nodiscard]] bool any_loan(const Loan& loan);

// A report made of two parts it owns: a Formatter (how to write) and a
// LoanFilter (what to include). It has no virtual functions and no base
// class; changing the format or the selection means passing different parts,
// not writing a new class.
// Invariant: formatter_ is not null and filter_ is not empty, except in a
// Report that has been moved from, which may only be destroyed or assigned to.
class Report {
public:
    // Takes ownership of the formatter (pass it with std::make_unique or
    // std::move) and keeps the filter by value.
    // Throws std::invalid_argument if formatter is null or filter is empty.
    Report(std::unique_ptr<const Formatter> formatter, LoanFilter filter);

    // Writes the loans the filter accepts, in the order given, in the
    // formatter's format. Reads the caller's vector; does not keep it.
    [[nodiscard]] std::string render(const std::vector<Loan>& loans) const;

private:
    // `const Formatter`: the report may only call const functions on it.
    std::unique_ptr<const Formatter> formatter_;  // has-a: owned, delegated to
    LoanFilter filter_;                           // has-a: owned by value
};
// [/snippet:report]

}  // namespace lld::composition
