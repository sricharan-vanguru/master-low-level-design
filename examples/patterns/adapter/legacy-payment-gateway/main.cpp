#include <iostream>
#include <string>
#include <vector>

#include "before.hpp"
#include "checkout.hpp"
#include "oldpay.hpp"
#include "oldpay_adapter.hpp"
#include "payments.hpp"

int main() {
    const std::vector<ChargeRequest> orders{
        {"A-1001", "tok_ok", 1234, Currency::eur},
        {"A-1002", "tok_expired", 5000, Currency::eur},
        {"A-1003", "tok_offline", 805, Currency::gbp},
    };

    // [snippet:before-usage]
    // `orders` holds three ChargeRequests, made above: A-1001 (tok_ok,
    // 1234 cents, EUR), A-1002 (tok_expired, 5000, EUR), and A-1003
    // (tok_offline, 805, GBP). The checkout is handed the vendor's
    // Terminal itself.
    oldpay::Terminal old_terminal{"shop-42"};
    for (const ChargeRequest& order : orders) {
        std::cout << "before: " << before::pay_for_order(order, old_terminal) << '\n';
    }
    // [/snippet:before-usage]

    // [snippet:usage]
    // The same three orders, through the adapter. main is the one place
    // that knows both sides: it creates the vendor's Terminal, wraps it in
    // an OldPayGateway, and hands the checkout only the gateway. The
    // terminal is declared first, so it is destroyed after the gateway
    // that borrows it (local objects are destroyed in reverse order).
    oldpay::Terminal terminal{"shop-42"};
    OldPayGateway gateway{terminal};
    for (const ChargeRequest& order : orders) {
        std::cout << pay_for_order(order, gateway) << '\n';
    }
    // [/snippet:usage]
}
