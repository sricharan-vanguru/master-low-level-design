#include "currency.hpp"

#include <stdexcept>
#include <utility>

namespace expenses {

RateTable::RateTable(Currency base, std::map<Currency, std::int64_t> rates)
    : base_(std::move(base)), rates_(std::move(rates)) {
    if (base_.empty()) throw std::invalid_argument("the base currency needs a code");
    for (const auto& [currency, rate] : rates_) {
        if (currency.empty()) throw std::invalid_argument("a currency needs a code");
        if (rate < 1 || rate > max_rate) {
            throw std::invalid_argument("the rate for " + currency + " is out of range");
        }
    }
    // try_emplace adds the base at one, or finds the rate already given
    // for it, which must then be one: the base converts to itself.
    if (rates_.try_emplace(base_, one).first->second != one) {
        throw std::invalid_argument("the base currency's rate must be one");
    }
}

// [snippet:to-base]
std::optional<Money> RateTable::to_base(Money amount, const Currency& currency) const {
    const auto found = rates_.find(currency);
    if (found == rates_.end()) return std::nullopt;  // unknown: the caller says why
    // amount * rate is the value in millionths of a cent. Adding half of
    // `one` before the integer division (which rounds down for values
    // >= 0) rounds to the nearest cent, with a half going up.
    return cents((amount.cents * found->second + one / 2) / one);
}
// [/snippet:to-base]

}  // namespace expenses
