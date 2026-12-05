#pragma once

#include <cstddef>
#include <memory>

#include "price_listener.hpp"
#include "price_update.hpp"
#include "subscription.hpp"

// [snippet:feed]
// Tells every subscribed listener about each price change, in the order
// they subscribed. Single-threaded. This is the subject: it keeps a list
// of listeners it does not own, and knows them only as PriceListener.
class PriceFeed final {
public:
    // Creates the (empty) listener list. Defined in price_feed.cpp.
    PriceFeed();
    PriceFeed(const PriceFeed&) = delete;  // subscriptions refer to this feed's list
    PriceFeed& operator=(const PriceFeed&) = delete;

    // Adds the listener at the end of the list and returns the handle that
    // keeps it there. The listener must outlive the returned Subscription.
    // [[nodiscard]]: a result that is ignored is destroyed at once, and that
    // unsubscribes straight away, so the compiler warns about it.
    [[nodiscard]] Subscription subscribe(PriceListener& listener);
    // Calls on_price(update) on every subscribed listener, in order. If a
    // listener throws, the exception leaves publish and the rest of the
    // listeners are not told about this update.
    void publish(const PriceUpdate& update);
    // How many listeners are subscribed (cancelled entries not counted).
    std::size_t listener_count() const;

private:
    // The feed is the only owner of the list. It is held by shared_ptr
    // only so that Subscription handles can watch it through weak_ptr and
    // notice when it is gone. ListenerList is only declared in the header
    // (subscription.hpp); its definition is private to price_feed.cpp.
    std::shared_ptr<ListenerList> listeners_;  // never null
};
// [/snippet:feed]
