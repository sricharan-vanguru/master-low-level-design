#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 4): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/sales_export.hpp.

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
struct Sale {
    std::string item;
    std::int64_t cents = 0;
};

// Writes a shop's sales to out, as text or as comma-separated values.
inline void export_sales(std::ostream& out, const std::vector<Sale>& sales, bool csv,
                         bool with_total, bool newest_first) {
    std::vector<Sale> rows = sales;  // a copy, so the caller's order is kept
    if (newest_first) {
        std::reverse(rows.begin(), rows.end());  // sales are stored oldest first
    }
    std::int64_t total = 0;
    for (const Sale& sale : rows) {
        total += sale.cents;
        if (csv) {
            out << sale.item << ',' << sale.cents << '\n';
        } else {
            out << sale.item << ": " << sale.cents << " cents\n";
        }
    }
    if (with_total) {
        out << (csv ? "total," : "Total: ") << total << (csv ? "\n" : " cents\n");
    }
}

// Two callers.
inline void end_of_day(std::ostream& out, const std::vector<Sale>& sales) {
    export_sales(out, sales, false, true, true);
}

inline void accounts_feed(std::ostream& out, const std::vector<Sale>& sales) {
    export_sales(out, sales, true, false, false);
}
// [/snippet:flawed]

}  // namespace prc_smell_flawed
