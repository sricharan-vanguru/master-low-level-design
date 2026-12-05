#pragma once

#include <string>

#include "payments.hpp"

// [snippet:checkout]
// Charges the order through whatever gateway it is given, and returns a
// message for the customer. The gateway is passed by reference and used
// only during the call; PaymentGateway& accepts any class derived from
// it, which is what lets the tests pass a fake.
std::string pay_for_order(const ChargeRequest& request, PaymentGateway& gateway);
// [/snippet:checkout]
