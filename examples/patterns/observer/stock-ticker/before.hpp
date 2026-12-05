#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "price_update.hpp"

namespace before {

// [snippet:before]
// The first version, before Observer. Three listener classes, each with its
// own differently named function, and a Ticker that knows all three.

// Shows the latest price of each symbol. `final` means no class can derive
// from it.
class PriceBoard final {
public:
    // latest_[symbol] finds the symbol's entry, or adds one if the symbol is
    // new, and the assignment overwrites the old price with the new one.
    void show(const PriceUpdate& update) { latest_[update.symbol] = update.cents; }
    std::string line() const;  // "ACME 99.50 | BOLT 20.00"
private:
    // Symbol to latest price in cents. A std::map keeps its keys sorted, so
    // line() lists the symbols in alphabetical order.
    std::map<std::string, int> latest_;
};

// Keeps one line of text, such as "ACME 99.50", for every update.
class TradeLog final {
public:
    void record(const PriceUpdate& update);
    // Returns a const reference: the caller reads the lines without copying
    // them, and cannot change them.
    const std::vector<std::string>& lines() const { return lines_; }
private:
    std::vector<std::string> lines_;
};

// Watches one symbol and records a message the first time its price falls
// below `below_cents`. It cannot stop being called, so after it fires it
// keeps a message and ignores every later update itself.
class DropAlert final {
public:
    DropAlert(std::string symbol, int below_cents);
    void check(const PriceUpdate& update);
    // Empty (std::nullopt) until the alert fires; then the message text.
    const std::optional<std::string>& message() const { return message_; }
private:
    std::string symbol_;
    int below_cents_;
    std::optional<std::string> message_;  // set once; after that, check does nothing
};

// The ticker calls every listener by name. It is handed the three listeners
// when it is built and keeps a reference to each (it owns none of them), so
// the set of listeners is fixed for the ticker's whole life: nothing can
// join later, and nothing can leave. The listeners must outlive the ticker.
class Ticker final {
public:
    // The `: board_{board}, ...` part is the member initializer list: it
    // binds each reference member to the object passed in. A reference must
    // be bound when it is created, so this is the only place to do it.
    Ticker(PriceBoard& board, TradeLog& log, DropAlert& alert)
        : board_{board}, log_{log}, alert_{alert} {}
    void publish(const PriceUpdate& update);
private:
    PriceBoard& board_;
    TradeLog& log_;
    DropAlert& alert_;
};
// [/snippet:before]

}  // namespace before
