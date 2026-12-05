#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 6): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/csv_writer.hpp.

#include <cstddef>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// Writes comma-separated values to a stream that someone else owns.
class CsvWriter {
public:
    void open(std::ostream& out) { out_ = &out; }
    void set_columns(std::vector<std::string> names) { columns_ = std::move(names); }
    void write_header() { write_line(columns_); }
    void write_row(const std::vector<std::string>& cells) { write_line(cells); }

private:
    void write_line(const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (i > 0) {
                *out_ << ',';  // a comma between cells, not before the first
            }
            *out_ << cells[i];  // *out_ is the stream that open was given
        }
        *out_ << '\n';
    }

    std::ostream* out_ = nullptr;  // null until open; used, not owned
    std::vector<std::string> columns_;
};

// A caller, written months later by someone else.
inline void export_members(std::ostream& out) {
    CsvWriter writer;
    writer.open(out);
    writer.write_header();
    writer.set_columns({"name", "email"});
    writer.write_row({"Ana", "ana@example.com"});
    writer.write_row({"Ben"});
}
// [/snippet:flawed]

}  // namespace prc_smell_flawed
