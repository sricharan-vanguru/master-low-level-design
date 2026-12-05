#pragma once

#include "billing.hpp"
#include "event.hpp"
#include "notifier.hpp"

namespace app {

// Subscribes billing and the notifier, in that order. Both must outlive
// every dispatcher that uses `subscribers`.
void wire(events::Subscribers& subscribers, billing::Billing& billing, notify::Notifier& notifier);

}  // namespace app
