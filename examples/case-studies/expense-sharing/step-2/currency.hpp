#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "money.hpp"

namespace expenses {

// A currency is known by its code, such as "EUR". This study assumes
// every currency has 100 minor units (cents) to the major unit; a currency
// such as the yen, with none, would need its own scale.
using Currency = std::string;

// [snippet:rates]
// Fixed exchange rates into the group's base currency, given up front and
// never changed. A rate says how many millionths of a base unit one unit
// of the other currency is worth: 1 USD = 0.92 EUR is 920'000. Integer
// millionths, not a double, so that a conversion is exact arithmetic
// followed by one rounding step that the tests can pin down.
class RateTable {
public:
    static constexpr std::int64_t one = 1'000'000;  // the rate of the base itself
    // The largest rate: 1,000 base units for one unit. With amounts up to
    // max_amount, amount * rate is at most 10^18, inside std::int64_t.
    static constexpr std::int64_t max_rate = 1'000 * one;

    // Throws std::invalid_argument for an empty code, a rate that is not
    // in 1 to max_rate, or a rate for the base other than one: a table set
    // up wrong is a bug in the caller, not a user's typing mistake.
    RateTable(Currency base, std::map<Currency, std::int64_t> rates);

    [[nodiscard]] const Currency& base() const { return base_; }

    // The one place where an amount changes currency. It multiplies by the
    // rate and rounds to the nearest cent, a half cent up: 0.005 becomes
    // 0.01 and 0.00499 becomes 0.00. It expects an amount of zero or more
    // (split_expense refuses negative ones before it gets here); for a
    // negative amount the integer division would not round half up.
    // Returns no value for a currency the table does not know.
    [[nodiscard]] std::optional<Money> to_base(Money amount, const Currency& currency) const;

private:
    Currency base_;
    std::map<Currency, std::int64_t> rates_;  // includes the base, at one
};
// [/snippet:rates]

}  // namespace expenses
