#include "wiring.hpp"

namespace app {

// [snippet:wiring]
// Start-up wiring: the one place that knows which component reacts to which
// event. For any one event, its handlers run in the order of these calls,
// so billing's handler runs before the notifier's. The lambdas capture billing
// and the notifier by reference ([&billing], [&notifier]), so the
// subscriptions hold no copies and own nothing; the components must outlive
// every dispatcher that uses these subscriptions.
void wire(events::Subscribers& subscribers, billing::Billing& billing, notify::Notifier& notifier) {
    using events::Publisher;  // lets the lambdas write Publisher, not events::Publisher
    // `const auto& event` is a generic lambda parameter; with on<E> the
    // event is a const E&. Billing gets `out` so it can publish FeeCharged.
    subscribers.on<domain::StudentSeated>(
        "billing", [&billing](const auto& event, Publisher& out) { billing.seated(event, out); });
    subscribers.on<domain::StudentPromoted>(
        "billing", [&billing](const auto& event, Publisher& out) { billing.promoted(event, out); });

    // One generic lambda, used for four event types: each on<E> below turns
    // it into a std::function for that E, and notifier.handle(event) then
    // picks the handle overload for that type. The notifier publishes
    // nothing, so the Publisher parameter is left unnamed.
    const auto tell = [&notifier](const auto& event, Publisher&) { notifier.handle(event); };
    subscribers.on<domain::StudentSeated>("notifier", tell);
    subscribers.on<domain::StudentWaitlisted>("notifier", tell);
    subscribers.on<domain::StudentPromoted>("notifier", tell);
    subscribers.on<billing::FeeCharged>("notifier", tell);
}
// [/snippet:wiring]

}  // namespace app
