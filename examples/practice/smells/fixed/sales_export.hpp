#pragma once

// PRC-06, snippet 4 reworked: the three bools become named options, so each
// call says what it asks for.
// Ownership: the caller owns the stream and the sales. Thread safety: none.

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace prc_smell_fixed {

// [snippet:fixed]
struct Sale {
    std::string item;
    std::int64_t cents = 0;
};

enum class Format { text, csv };
enum class SaleOrder { oldest_first, newest_first };

// Every option has a name and a default, so a caller sets only what differs.
struct ExportOptions {
    Format format = Format::text;
    bool with_total = false;
    SaleOrder order = SaleOrder::oldest_first;
};

inline void export_sales(std::ostream& out, const std::vector<Sale>& sales,
                         const ExportOptions& options) {
    const bool csv = options.format == Format::csv;
    std::vector<Sale> rows = sales;  // a copy, so the caller's order is kept
    if (options.order == SaleOrder::newest_first) {
        std::reverse(rows.begin(), rows.end());  // sales are stored oldest first
    }
    std::int64_t total = 0;
    for (const Sale& sale : rows) {
        total += sale.cents;
        out << sale.item << (csv ? "," : ": ") << sale.cents << (csv ? "\n" : " cents\n");
    }
    if (options.with_total) {
        out << (csv ? "total," : "Total: ") << total << (csv ? "\n" : " cents\n");
    }
}

// Designated initialisers: each call names what it sets.
inline void end_of_day(std::ostream& out, const std::vector<Sale>& sales) {
    export_sales(out, sales, {.with_total = true, .order = SaleOrder::newest_first});
}

inline void accounts_feed(std::ostream& out, const std::vector<Sale>& sales) {
    export_sales(out, sales, {.format = Format::csv});
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
