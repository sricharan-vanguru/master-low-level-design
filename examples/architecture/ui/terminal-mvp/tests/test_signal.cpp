#include <memory>

#include "lld_test.hpp"
#include "signal.hpp"

// [snippet:signal-tests]
LLD_TEST(destroying_the_subscription_disconnects) {
    ui::Signal signal;
    int calls = 0;
    {
        const ui::Subscription subscription = signal.connect([&] { ++calls; });
        signal.emit();
    }
    signal.emit();
    LLD_CHECK_EQ(calls, 1);
}

LLD_TEST(a_subscription_may_outlive_its_signal) {
    ui::Subscription subscription;
    {
        ui::Signal signal;
        subscription = signal.connect([] {});
    }
    subscription.cancel();  // the slots are gone; nothing to do
    LLD_CHECK(true);
}

LLD_TEST(a_moved_subscription_still_disconnects_once) {
    ui::Signal signal;
    int calls = 0;
    ui::Subscription first = signal.connect([&] { ++calls; });
    ui::Subscription second = std::move(first);
    first.cancel();  // moved from: connected to nothing
    signal.emit();
    second.cancel();
    signal.emit();
    LLD_CHECK_EQ(calls, 1);
}
// [/snippet:signal-tests]
