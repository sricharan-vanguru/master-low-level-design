#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "price_feed.hpp"
#include "price_listener.hpp"
#include "price_update.hpp"
#include "subscription.hpp"

// [snippet:listeners]
// Three concrete listeners. Each derives from PriceListener and writes its
// own on_price; the feed calls them all through that one function name.
// Like every PriceListener, they cannot be copied or moved.

// Shows the latest price of every symbol it has heard about.
class PriceBoard final : public PriceListener {
public:
    // `override` asks the compiler to check that this really replaces the
    // virtual on_price. latest_[symbol] adds the symbol if it is new, then
    // the new price overwrites the old one. std::map keeps symbols sorted.
    void on_price(const PriceUpdate& update) override { latest_[update.symbol] = update.cents; }
    std::string line() const;  // "ACME 98.00 | BOLT 21.00"
private:
    std::map<std::string, int> latest_;
};

// Keeps every update it hears, as text.
class TradeLog final : public PriceListener {
public:
    void on_price(const PriceUpdate& update) override;
    const std::vector<std::string>& lines() const { return lines_; }
private:
    std::vector<std::string> lines_;
};

// Fires once, when one symbol falls below a price, then unsubscribes
// itself. It owns its subscription, so destroying the alert also
// unsubscribes it.
class DropAlert final : public PriceListener {
public:
    // Subscribes itself to `feed` while being constructed.
    DropAlert(PriceFeed& feed, std::string symbol, int below_cents);
    void on_price(const PriceUpdate& update) override;
    // Empty (std::nullopt) until the alert fires; then the message text.
    const std::optional<std::string>& message() const { return message_; }
    // True until it fires (or the feed is gone): asks its own handle.
    bool watching() const { return subscription_.active(); }
private:
    std::string symbol_;
    int below_cents_;
    std::optional<std::string> message_;
    // Members are built in the order they are declared and destroyed in
    // the reverse order. So the subscription is made after the data that
    // on_price reads, and is cancelled before that data is destroyed.
    Subscription subscription_;  // declared last, so destroyed first
};
// [/snippet:listeners]
