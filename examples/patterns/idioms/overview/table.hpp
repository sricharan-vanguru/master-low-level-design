#pragma once

#include <memory>
#include <string>
#include <vector>

// [snippet:pimpl]
// PImpl: the header shows only a pointer to an incomplete Impl, so the
// private data can change without recompiling the code that includes this.
// TableFormatter collects rows of text and lays them out in aligned
// columns. Everything it stores lives in Impl, which this header never
// defines.
class TableFormatter {
public:
    TableFormatter();
    // Only declared here. Destroying the unique_ptr<Impl> deletes the Impl,
    // and that needs Impl's full definition, which only table.cpp has.
    ~TableFormatter();  // defined in table.cpp, where Impl is complete
    TableFormatter(TableFormatter&&) noexcept;
    TableFormatter& operator=(TableFormatter&&) noexcept;
    // Not copyable: declaring the moves stops the compiler generating copies.

    // Throws std::invalid_argument if the row is empty, or has a different
    // number of columns from the first row. Takes the row by value, so a
    // caller can move a vector in; a refused row leaves the table unchanged.
    void add_row(std::vector<std::string> row);

    // Each column padded to its widest entry (counted in bytes), two spaces
    // apart, one line per row, with no trailing spaces.
    std::string render() const;

private:
    // Declared, not defined: Impl is an incomplete type here. A pointer to
    // an incomplete type is allowed, which is the whole trick.
    struct Impl;
    std::unique_ptr<Impl> impl_;  // never null, unless moved from
};
// [/snippet:pimpl]
