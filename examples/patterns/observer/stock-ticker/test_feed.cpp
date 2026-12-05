#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "listeners.hpp"
#include "lld_test.hpp"
#include "price_feed.hpp"
#include "subscription.hpp"

namespace {
// A listener for tests: writes "name:SYMBOL" to a shared list, then runs
// an optional action, so a test can make it do things during a notification.
class Recorder final : public PriceListener {
public:
    Recorder(std::string name, std::vector<std::string>& heard)
        : name_{std::move(name)}, heard_{heard} {}
    void on_price(const PriceUpdate& update) override {
        heard_.push_back(name_ + ':' + update.symbol);
        if (action) {
            action();
        }
    }
    std::function<void()> action;
private:
    std::string name_;
    std::vector<std::string>& heard_;
};

// "a b c": the list as one string, so a failed check prints it.
std::string joined(const std::vector<std::string>& words) {
    std::string text;
    for (const std::string& word : words) {
        text += (text.empty() ? "" : " ") + word;
    }
    return text;
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, and prints both values, if they are not equal. They come from
// the site's small test header, lld_test.hpp.
//
// The ticker works; every listener is wired in by name.
// Set-up: one board, log, and alert (watching ACME below 100.00), all
// handed to the ticker. Two ACME prices, both below 100.00, are published.
// Proves: the board kept the latest price, the log has both lines, and the
// alert's message describes the first drop, not the second.
LLD_TEST(before_the_ticker_calls_each_listener_it_was_built_with) {
    before::PriceBoard board;
    before::TradeLog log;
    before::DropAlert alert{"ACME", 10'000};
    before::Ticker ticker{board, log, alert};
    ticker.publish({"ACME", 9'950});
    ticker.publish({"ACME", 9'800});
    LLD_CHECK_EQ(board.line(), std::string{"ACME 98.00"});
    LLD_CHECK_EQ(log.lines().size(), std::size_t{2});
    // Still called after it fired; its own flag keeps it quiet.
    LLD_CHECK_EQ(alert.message().value_or(""), std::string{"ACME fell below 100.00: 99.50"});
}
// [/snippet:before-tests]

// [snippet:tests]
// Helpers used below (defined above this region, in an unnamed namespace):
// - Recorder is a test listener. Each on_price adds "name:SYMBOL" to a
//   shared vector of strings, `heard`, and then runs `action` if one was
//   set. `action` is a std::function<void()>: any function or lambda that
//   takes nothing and returns nothing. That lets a test make a listener
//   cancel, subscribe, publish, or throw in the middle of a notification.
// - joined(heard) puts the strings into one, separated by spaces, so a
//   whole order of calls is checked in one LLD_CHECK_EQ.
// LLD_CHECK(condition) fails if the condition is false, and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception.
//
// static_assert is checked by the compiler, not when the tests run: the
// file does not compile if one is false. These four pin down the copy and
// move rules: listeners cannot be copied or moved (the feed knows them by
// address), and a Subscription cannot be copied but can be moved, without
// throwing.
static_assert(!std::is_copy_constructible_v<PriceBoard>);
static_assert(!std::is_move_constructible_v<PriceBoard>);  // known by address
static_assert(!std::is_copy_constructible_v<Subscription>);
static_assert(std::is_nothrow_move_constructible_v<Subscription>);

// Two listeners, two updates: each update reaches both, in subscription
// order, before the next update starts.
LLD_TEST(listeners_hear_every_update_in_the_order_they_subscribed) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder first{"first", heard};
    Recorder second{"second", heard};
    const Subscription a = feed.subscribe(first);
    const Subscription b = feed.subscribe(second);
    feed.publish({"ACME", 100});
    feed.publish({"BOLT", 200});
    LLD_CHECK_EQ(joined(heard), std::string{"first:ACME second:ACME first:BOLT second:BOLT"});
}

// The handle lives only inside the inner block. The first update is heard;
// after the block's closing brace the handle's destructor has unsubscribed,
// so the second update is not heard and no listener is left.
LLD_TEST(destroying_a_subscription_unsubscribes) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder recorder{"r", heard};
    {
        const Subscription subscription = feed.subscribe(recorder);
        feed.publish({"ACME", 100});
    }
    feed.publish({"ACME", 101});
    LLD_CHECK_EQ(heard.size(), std::size_t{1});
    LLD_CHECK_EQ(feed.listener_count(), std::size_t{0});
}

// FR-4. The list is [before, alert, after]. The alert fires on 99.50 and
// cancels itself in the middle of the round; `after` is still told, so the
// loop was not disturbed. A second drop (90.00) does not reach the alert:
// its message still names 99.50, and two listeners are left.
LLD_TEST(a_listener_can_unsubscribe_itself_during_a_notification) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder before_alert{"before", heard};
    const Subscription a = feed.subscribe(before_alert);
    DropAlert alert{feed, "ACME", 10'000};
    Recorder after_alert{"after", heard};
    const Subscription c = feed.subscribe(after_alert);

    feed.publish({"ACME", 9'950});  // the alert cancels itself in the middle
    LLD_CHECK(!alert.watching());
    LLD_CHECK_EQ(joined(heard), std::string{"before:ACME after:ACME"});
    feed.publish({"ACME", 9'000});
    LLD_CHECK_EQ(alert.message().value_or(""), std::string{"ACME fell below 100.00: 99.50"});
    LLD_CHECK_EQ(feed.listener_count(), std::size_t{2});
}

// `first` cancels `second`'s handle while the round is running. The lambda
// captures b by reference ([&b]) so it cancels the real handle, not a copy
// (a Subscription cannot be copied anyway). Proves: a marked entry is
// skipped later in the same round, so `second` hears nothing.
LLD_TEST(a_listener_cancelled_during_a_round_is_not_called_later_in_it) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder first{"first", heard};
    Recorder second{"second", heard};
    const Subscription a = feed.subscribe(first);
    Subscription b = feed.subscribe(second);
    first.action = [&b] { b.cancel(); };
    feed.publish({"ACME", 100});
    LLD_CHECK_EQ(joined(heard), std::string{"first:ACME"});
}

// `first` subscribes `late` during the ACME round (only once: the
// `if (!added.active())` stops a second subscription on BOLT). [&]
// captures everything it uses by reference. Proves: `late` misses ACME,
// because publish counted the entries before the loop, and hears BOLT.
LLD_TEST(a_listener_added_during_a_round_waits_for_the_next_update) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder first{"first", heard};
    Recorder late{"late", heard};
    const Subscription a = feed.subscribe(first);
    Subscription added;
    first.action = [&] {
        if (!added.active()) {
            added = feed.subscribe(late);  // may move the vector's storage
        }
    };
    feed.publish({"ACME", 100});
    feed.publish({"BOLT", 200});
    LLD_CHECK_EQ(joined(heard), std::string{"first:ACME first:BOLT late:BOLT"});
}

// On its first call (heard.size() is 1, its own ACME entry), `converter`
// cancels `log` and publishes a second update from inside the first round.
// The nested round reaches only `converter` (log is marked). Back in the
// outer round, log is skipped too. Proves: nested publish works, and the
// cancel made inside it holds in both rounds.
LLD_TEST(a_listener_may_publish_during_a_notification) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder converter{"converter", heard};
    Recorder log{"log", heard};
    const Subscription a = feed.subscribe(converter);
    Subscription b = feed.subscribe(log);
    converter.action = [&] {
        if (heard.size() == 1) {
            b.cancel();                        // cancelled inside the outer round...
            feed.publish({"ACME-EUR", 90});    // ...and a nested round runs
        }
    };
    feed.publish({"ACME", 100});
    LLD_CHECK_EQ(joined(heard), std::string{"converter:ACME converter:ACME-EUR"});
    LLD_CHECK_EQ(feed.listener_count(), std::size_t{1});
}

// With [first, second, third], an inner round that removed entries
// would shift second and third down under the outer loop.
// `first` cancels itself and publishes BOLT from inside the ACME round.
// Proves: the inner round leaves the marked entry in place, so the outer
// loop still reaches second and third at indexes 1 and 2 (if it had been
// removed, the outer loop would skip second and then read past the end);
// the entry goes when the outer round ends (count 2).
LLD_TEST(a_nested_round_does_not_remove_entries_under_the_outer_one) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder first{"first", heard};
    Recorder second{"second", heard};
    Recorder third{"third", heard};
    Subscription a = feed.subscribe(first);
    const Subscription b = feed.subscribe(second);
    const Subscription c = feed.subscribe(third);
    first.action = [&] {
        a.cancel();                     // marked, not removed: the outer round is running
        feed.publish({"BOLT", 2000});  // the inner round must not remove it either
    };
    feed.publish({"ACME", 100});
    LLD_CHECK_EQ(joined(heard),
                 std::string{"first:ACME second:BOLT third:BOLT second:ACME third:ACME"});
    LLD_CHECK_EQ(feed.listener_count(), std::size_t{2});
}

// `thrower` cancels itself and then throws. Proves: the exception reaches
// the caller of publish; `next` is not told about ACME (the round ended);
// the cancel made just before the throw still counts (count 1); and the
// next publish works normally. (The Round guard's destructor also ran as
// the exception left publish, so depth is back to 0 and the marked entry
// was removed, but listener_count would read 1 even if it had not been.)
LLD_TEST(a_throwing_listener_ends_the_round_but_not_the_feed) {
    PriceFeed feed;
    std::vector<std::string> heard;
    Recorder thrower{"thrower", heard};
    Recorder next{"next", heard};
    Subscription a = feed.subscribe(thrower);
    const Subscription b = feed.subscribe(next);
    thrower.action = [&a] {
        a.cancel();
        throw std::runtime_error{"listener failed"};
    };
    LLD_CHECK_THROWS(feed.publish({"ACME", 100}), std::runtime_error);
    LLD_CHECK_EQ(feed.listener_count(), std::size_t{1});  // the cancel still took effect
    feed.publish({"BOLT", 200});
    LLD_CHECK_EQ(joined(heard), std::string{"thrower:ACME next:BOLT"});
}

// Moving a handle leaves the old one inactive and the new one active, and
// the move did not unsubscribe (the update is heard). When the feed is
// destroyed at the block's end, the kept handle becomes inactive, and
// cancelling it then is safe. std::move(first) lets the move assignment
// take first's place.
LLD_TEST(a_subscription_has_one_owner_and_outlives_the_feed_safely) {
    std::vector<std::string> heard;
    Recorder recorder{"r", heard};
    Subscription kept;
    {
        PriceFeed feed;
        Subscription first = feed.subscribe(recorder);
        kept = std::move(first);
        LLD_CHECK(!first.active());  // NOLINT: checking the moved-from state on purpose
        LLD_CHECK(kept.active());
        feed.publish({"ACME", 100});
    }
    LLD_CHECK(!kept.active());
    kept.cancel();  // nothing to do, and no crash
    LLD_CHECK_EQ(heard.size(), std::size_t{1});
}
// [/snippet:tests]
