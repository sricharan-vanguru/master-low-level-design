#include <iostream>
#include <string>

#include "listeners.hpp"
#include "price_feed.hpp"
#include "subscription.hpp"

int main() {
    // [snippet:usage]
    // The feed is declared first, so it is destroyed last, after every
    // listener and handle below.
    PriceFeed feed;
    PriceBoard board;
    // Each subscription is declared after its listener, so it is destroyed first.
    const Subscription board_subscription = feed.subscribe(board);
    TradeLog log;
    // Not const: it is cancelled by hand further down.
    Subscription log_subscription = feed.subscribe(log);
    // The alert holds its own subscription. 10'000 is 10000 cents (100.00):
    // the ' is only a digit separator, for reading.
    DropAlert alert{feed, "ACME", 10'000};
    std::cout << "listeners: " << feed.listener_count() << '\n';

    // {"ACME", 10'150} builds a PriceUpdate in place: symbol, then cents.
    feed.publish({"ACME", 10'150});
    feed.publish({"BOLT", 2'000});
    feed.publish({"ACME", 9'950});  // the alert fires and unsubscribes
    feed.publish({"ACME", 9'800});  // the alert no longer hears this
    std::cout << "board: " << board.line() << '\n';
    // value_or gives the optional's text, or "none" if it is empty.
    std::cout << "alert: " << alert.message().value_or("none") << '\n';
    std::cout << "alert still watching: " << (alert.watching() ? "yes" : "no") << '\n';
    std::cout << "listeners: " << feed.listener_count() << '\n';

    // A block: everything declared inside is destroyed at its closing brace,
    // in reverse order, the handle before the log.
    {
        TradeLog short_log;
        const Subscription short_subscription = feed.subscribe(short_log);
        feed.publish({"BOLT", 2'100});
        std::cout << "short log heard " << short_log.lines().size() << " update\n";
    }  // short_subscription is destroyed before short_log: it unsubscribes
    std::cout << "listeners after the block: " << feed.listener_count() << '\n';

    log_subscription.cancel();
    feed.publish({"ACME", 9'900});
    std::cout << "log heard " << log.lines().size() << " updates:";
    for (const std::string& line : log.lines()) {
        std::cout << ' ' << line << ';';
    }
    std::cout << "\nboard: " << board.line() << '\n';
    // [/snippet:usage]

    // [snippet:feed-first]
    // The opposite order: the handle outlives the feed.
    TradeLog survivor;
    Subscription outlived;  // empty for now
    {
        PriceFeed short_feed;
        // Move assignment: outlived takes the place from the returned
        // temporary handle, which is left empty and then destroyed harmlessly.
        outlived = short_feed.subscribe(survivor);
        std::cout << "while the feed lives, active: " << (outlived.active() ? "yes" : "no")
                  << '\n';
    }  // the feed and its list are destroyed; the handle only observed them
    // The handle's weak_ptr has expired, so active() is false.
    std::cout << "after the feed is gone, active: " << (outlived.active() ? "yes" : "no")
              << '\n';
    outlived.cancel();  // safe: nothing to do
    // [/snippet:feed-first]
}
