#pragma once

#include "price_update.hpp"

// [snippet:listener]
// Anything that wants to hear about price changes: the observer interface.
// The feed only knows this type, never PriceBoard or TradeLog, so a new
// kind of listener needs no change to the feed.
class PriceListener {
public:
    // Virtual, so destroying a listener through a PriceListener pointer or
    // reference runs the destructor of the real (derived) class too.
    virtual ~PriceListener() = default;
    // `= 0` makes this pure virtual: PriceListener has no body for it, and
    // every concrete listener must write its own (marked `override`). The
    // feed calls it once per update; the listener decides what it means.
    virtual void on_price(const PriceUpdate& update) = 0;

    // The feed knows each listener by its address, so a listener is never
    // copied or moved: a copy would have a different address.
    PriceListener(const PriceListener&) = delete;
    PriceListener& operator=(const PriceListener&) = delete;

protected:
    // Protected: only a derived class can construct a PriceListener, so
    // nobody can try to make a bare "listener of nothing".
    PriceListener() = default;
};
// [/snippet:listener]
