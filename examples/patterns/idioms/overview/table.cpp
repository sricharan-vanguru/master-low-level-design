#include "table.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

// [snippet:pimpl-impl]
// The private data, defined only in this file. Changing these members
// recompiles table.cpp alone, not the files that include table.hpp.
struct TableFormatter::Impl {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::size_t> widths;  // the widest entry in each column
};

// Each TableFormatter puts its own Impl on the heap, owned by impl_.
TableFormatter::TableFormatter() : impl_{std::make_unique<Impl>()} {}
// `= default` here, after Impl's definition, so the compiler can write
// the code that deletes an Impl. The two moves just move impl_ across.
TableFormatter::~TableFormatter() = default;
TableFormatter::TableFormatter(TableFormatter&&) noexcept = default;
TableFormatter& TableFormatter::operator=(TableFormatter&&) noexcept = default;

// Checks the row, works out the new column widths in a copy, and only then
// stores both. Every step that could throw (the vector copy and resize,
// and push_back, which leaves rows as it was if it throws) comes before
// widths is replaced, so a throw leaves the table as it was.
void TableFormatter::add_row(std::vector<std::string> row) {
    // Refuse an empty row. Once the table has rows, widths has one entry
    // per column, so a row of a different size is refused too. The first
    // row may have any size of at least 1; it sets the column count.
    if (row.empty() || (!impl_->rows.empty() && row.size() != impl_->widths.size())) {
        throw std::invalid_argument{"TableFormatter: every row needs the same number of columns"};
    }
    std::vector<std::size_t> widths = impl_->widths;  // changed only once the row is stored
    // For the first row, widths is empty and grows to one 0 per column; for
    // later rows it already has that size, and resize changes nothing.
    widths.resize(row.size(), 0);
    // Each column's width is the longest text seen so far in that column.
    for (std::size_t i = 0; i < row.size(); ++i) {
        widths[i] = std::max(widths[i], row[i].size());
    }
    impl_->rows.push_back(std::move(row));  // move the strings in, no copy
    impl_->widths = std::move(widths);      // cannot throw: a vector move
}
// [/snippet:pimpl-impl]

std::string TableFormatter::render() const {
    std::string out;
    for (const std::vector<std::string>& row : impl_->rows) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            out += row[i];
            if (i + 1 < row.size()) {
                out.append(impl_->widths[i] - row[i].size() + 2, ' ');
            }
        }
        out += '\n';
    }
    return out;
}
