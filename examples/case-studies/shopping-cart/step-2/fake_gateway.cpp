#include "fake_gateway.hpp"

#include <stdexcept>
#include <utility>

namespace shop {

// Takes the planned failure, if any. A request that "never arrived" stops
// there and leaves no record. Otherwise it answers as a real provider
// would (a repeat gets the first answer, a clash is a conflict, a new key
// is approved or declined), records a new key, and, for an applied
// failure, then hides the answer behind unavailable.
ChargeReply FakeGateway::charge(const std::string& key, const CustomerId& customer, Money amount) {
    if (amount <= Money{}) throw std::invalid_argument("a charge must be positive");
    ++calls_;
    // std::exchange reads failure_ and empties it in one step: a planned
    // failure is used by exactly one call.
    const std::optional<bool> failure = std::exchange(failure_, std::nullopt);
    // failure is true if a failure was planned; *failure is its applied flag.
    if (failure && !*failure) return {ChargeStatus::unavailable, ""};  // never arrived

    ChargeReply reply;
    // An if with an initializer: found is set up, then tested, and lives
    // only inside this if and its else.
    if (const auto found = by_key_.find(key); found != by_key_.end()) {
        const Record& first = found->second;
        reply = first.customer == customer && first.amount == amount ? first.reply
                                                                     : ChargeReply{ChargeStatus::conflict, ""};
    } else {
        reply = declined_.count(customer) != 0 ? ChargeReply{ChargeStatus::declined, "Your card was declined."}
                                               : ChargeReply{ChargeStatus::approved, ""};
        by_key_.emplace(key, Record{customer, amount, reply});
        if (reply.status == ChargeStatus::approved) ++approved_;
    }
    if (failure) return {ChargeStatus::unavailable, ""};  // applied, and the answer lost
    return reply;
}

// The sum of the customer's approved charges. One record per key, so a
// key sent many times counts once.
Money FakeGateway::charged(const CustomerId& customer) const {
    Money total;
    for (const auto& [key, record] : by_key_) {
        if (record.customer == customer && record.reply.status == ChargeStatus::approved) {
            total = total + record.amount;
        }
    }
    return total;
}

}  // namespace shop
