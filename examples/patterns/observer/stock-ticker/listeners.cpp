#include "listeners.hpp"

#include <string>
#include <utility>

std::string PriceBoard::line() const {
    std::string text;
    for (const auto& [symbol, cents] : latest_) {
        text += (text.empty() ? "" : " | ") + symbol + ' ' + money(cents);
    }
    return text;
}

void TradeLog::on_price(const PriceUpdate& update) {
    lines_.push_back(update.symbol + ' ' + money(update.cents));
}

// [snippet:alert-impl]
// The alert subscribes itself: `*this` is the alert being built, passed as
// the PriceListener& that subscribe wants, and the returned handle
// initializes subscription_ directly. This is safe even though the
// constructor has not finished, because subscribe only stores the address;
// the feed calls on_price only from a later publish. `symbol` is taken by
// value, so it is the alert's own string; std::move hands it to the member
// instead of copying it again.
DropAlert::DropAlert(PriceFeed& feed, std::string symbol, int below_cents)
    : symbol_{std::move(symbol)},
      below_cents_{below_cents},
      subscription_{feed.subscribe(*this)} {}

// Ignores other symbols and prices at or above the limit (an early
// return). Otherwise it records the message once and unsubscribes, so it
// is never called again and needs no "already fired" flag.
void DropAlert::on_price(const PriceUpdate& update) {
    if (update.symbol != symbol_ || update.cents >= below_cents_) {
        return;
    }
    message_ = symbol_ + " fell below " + money(below_cents_) + ": " + money(update.cents);
    // This runs inside the feed's publish loop. cancel only marks the
    // alert's entry (null pointer); the entry is removed after the round.
    subscription_.cancel();  // during a notification: the feed must allow it
}
// [/snippet:alert-impl]
