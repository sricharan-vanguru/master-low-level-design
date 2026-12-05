#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "expression.hpp"

// [snippet:before]
namespace before {

// One row: the rule applies if all of `all_of` are true and none of
// `none_of` are. A rule with several rows applies if any row does.
// So a table can say "this and this, but not that" in one row, and "or"
// only by adding more rows. A rule such as "(member or staff) and
// (express or gift)" needs one row for each combination: 2 x 2 = 4.
struct Row {
    std::string rule;
    std::vector<std::string> all_of;
    std::vector<std::string> none_of;
};

// True if any row named `rule` applies to an order whose true facts are
// `true_facts`. An unknown rule name (or a misspelled fact) is not an
// error here: no row matches, so the answer is simply false.
bool applies(const std::vector<Row>& table, std::string_view rule,
             const rules::Names& true_facts);
// How many rows the table spends on `rule`.
std::size_t rows_for(const std::vector<Row>& table, std::string_view rule);

}  // namespace before
// [/snippet:before]
