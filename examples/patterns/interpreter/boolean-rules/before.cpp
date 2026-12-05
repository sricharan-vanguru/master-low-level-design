#include "before.hpp"

#include <algorithm>

namespace before {

namespace {

bool row_applies(const Row& row, const rules::Names& true_facts) {
    const auto is_true = [&](const std::string& f) { return true_facts.contains(f); };
    return std::ranges::all_of(row.all_of, is_true) &&
           std::ranges::none_of(row.none_of, is_true);
}

}  // namespace

bool applies(const std::vector<Row>& table, std::string_view rule,
             const rules::Names& true_facts) {
    return std::ranges::any_of(table, [&](const Row& row) {
        return row.rule == rule && row_applies(row, true_facts);
    });
}

std::size_t rows_for(const std::vector<Row>& table, std::string_view rule) {
    return static_cast<std::size_t>(
        std::ranges::count_if(table, [&](const Row& row) { return row.rule == rule; }));
}

}  // namespace before
