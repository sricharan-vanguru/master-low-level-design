#include "before.hpp"

#include <string>
#include <utility>

namespace before {

std::string PriceBoard::line() const {
    std::string text;
    for (const auto& [symbol, cents] : latest_) {
        text += (text.empty() ? "" : " | ") + symbol + ' ' + money(cents);
    }
    return text;
}

void TradeLog::record(const PriceUpdate& update) {
    lines_.push_back(update.symbol + ' ' + money(update.cents));
}

DropAlert::DropAlert(std::string symbol, int below_cents)
    : symbol_{std::move(symbol)}, below_cents_{below_cents} {}

void DropAlert::check(const PriceUpdate& update) {
    if (message_ || update.symbol != symbol_ || update.cents >= below_cents_) {
        return;
    }
    message_ = symbol_ + " fell below " + money(below_cents_) + ": " + money(update.cents);
}

// [snippet:before-impl]
// Passes one update to each listener, always in this fixed order. Each
// listener has its own function name (show, record, check), so the ticker
// must know every listener's type to call it.
void Ticker::publish(const PriceUpdate& update) {
    board_.show(update);
    log_.record(update);
    alert_.check(update);  // a fourth listener means a fourth line, a fourth
                           // member, and a new constructor parameter
}
// [/snippet:before-impl]

}  // namespace before
