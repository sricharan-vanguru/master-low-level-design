#include "oldpay.hpp"

#include <cctype>
#include <cstdio>
#include <string>
#include <utility>

namespace oldpay {
namespace {
// "digits.dd", at most 99999.99, as the vendor documents.
bool valid_amount(const std::string& amount) {
    const auto dot = amount.find('.');
    if (dot == std::string::npos || dot == 0 || dot > 5 || amount.size() != dot + 3) {
        return false;
    }
    for (std::size_t i = 0; i < amount.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(amount[i]);
        if (i != dot && (c < '0' || c > '9')) {
            return false;
        }
    }
    return true;
}
}  // namespace

Terminal::Terminal(std::string merchant_id) : merchant_id_{std::move(merchant_id)} {}

// The stub decides the answer from the card token, the way a vendor's
// test environment often does.
Response Terminal::authorize(const std::string& card_token, const std::string& amount,
                             int currency) {
    log.push_back(amount + " " + std::to_string(currency));
    if (card_token == "tok_offline") {
        throw LinkDown{"no route to the payment host"};
    }
    if (!valid_amount(amount)) {
        return {13, ""};  // the vendor's "invalid amount"
    }
    if (currency != 978 && currency != 840 && currency != 826) {
        return {12, ""};  // the vendor's "invalid transaction"
    }
    if (card_token == "tok_no_funds") {
        return {51, ""};
    }
    if (card_token == "tok_expired") {
        return {54, ""};
    }
    if (card_token == "tok_issuer_down") {
        return {91, ""};
    }
    if (card_token != "tok_ok") {
        return {14, ""};  // the vendor's "invalid card number"
    }
    char reference[16];
    std::snprintf(reference, sizeof reference, "OP-%06d", next_reference_++);
    return {0, reference};
}

}  // namespace oldpay
