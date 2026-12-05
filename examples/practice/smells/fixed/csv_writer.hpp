#pragma once

// PRC-06, snippet 6 reworked: a writer that cannot exist without a stream and
// its columns, writes the header itself, and refuses a short row.
// Ownership: the writer uses a stream that the caller owns; the stream must
// outlive the writer. Thread safety: none.

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace prc_smell_fixed {

// [snippet:fixed]
class CsvWriter {
public:
    // Everything the writer needs comes in at once, so there is no
    // half-ready writer. Throws std::invalid_argument for no columns.
    CsvWriter(std::ostream& out, std::vector<std::string> columns)
        : out_(&out), columns_(std::move(columns)) {
        if (columns_.empty()) {
            throw std::invalid_argument("a CSV file needs at least one column");
        }
        write_line(columns_);  // the header, always first, exactly once
    }

    // Throws std::invalid_argument, and writes nothing, for a row whose
    // number of cells is not the number of columns.
    void write_row(const std::vector<std::string>& cells) {
        if (cells.size() != columns_.size()) {
            throw std::invalid_argument("a row needs one cell for each column");
        }
        write_line(cells);
    }

private:
    void write_line(const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (i > 0) {
                *out_ << ',';
            }
            *out_ << cells[i];
        }
        *out_ << '\n';
    }

    std::ostream* out_;  // never null; used, not owned
    std::vector<std::string> columns_;
};

inline void export_members(std::ostream& out) {
    CsvWriter writer(out, {"name", "email"});
    writer.write_row({"Ana", "ana@example.com"});
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
