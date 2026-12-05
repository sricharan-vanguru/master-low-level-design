#pragma once

#include <string>

#include "oldpay.hpp"
#include "payments.hpp"

namespace before {

// [snippet:before]
// The checkout calls the vendor directly.
std::string pay_for_order(const ChargeRequest& request, oldpay::Terminal& terminal);
// [/snippet:before]

}  // namespace before
