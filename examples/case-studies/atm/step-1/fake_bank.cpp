#include "fake_bank.hpp"

#include <stdexcept>
#include <utility>

namespace atm {

void FakeBank::open_account(const std::string& card, std::string pin, Money balance) {
    if (!accounts_.try_emplace(card, Account{std::move(pin), balance}).second) {
        throw std::invalid_argument("account opened twice");
    }
}

Money FakeBank::held(const std::string& card) const {
    Money total;
    for (const auto& [id, hold] : holds_) {
        if (hold.card == card && hold.state == HoldState::held) total = total + hold.amount;
    }
    return total;
}

bool FakeBank::failing(BankCall call, bool& applied) {
    const auto found = failures_.find(call);
    if (found == failures_.end()) return false;
    applied = found->second;
    failures_.erase(found);
    return true;
}

PinReply FakeBank::verify(const std::string& card, const PinBlock& pin) {
    bool applied = false;
    if (failing(BankCall::verify, applied)) return {};
    const auto found = accounts_.find(card);
    if (found == accounts_.end()) return {PinResult::card_unknown};
    Account& account = found->second;
    if (account.blocked) return {PinResult::card_retained};
    if (toy::unseal(pin, pin_key_) != account.pin) {
        if (++account.wrong >= max_tries) {
            account.blocked = true;
            return {PinResult::card_retained};
        }
        return {PinResult::wrong_pin, "", max_tries - account.wrong};
    }
    account.wrong = 0;
    std::string session = "s-" + std::to_string(next_session_++);
    sessions_.emplace(session, card);
    return {PinResult::accepted, std::move(session)};
}

BalanceReply FakeBank::available(const std::string& session) {
    bool applied = false;
    if (failing(BankCall::available, applied)) return {};
    const auto found = sessions_.find(session);
    if (found == sessions_.end()) return {BankStatus::unknown};
    return {BankStatus::ok, balance(found->second) - held(found->second)};
}

BankStatus FakeBank::hold(const std::string& session, const TxnId& id, Money amount) {
    if (amount <= Money{}) throw std::invalid_argument("a hold must be for more than zero");
    bool applied = false;
    const bool fail = failing(BankCall::hold, applied);
    if (fail && !applied) return BankStatus::unavailable;

    BankStatus status = BankStatus::ok;
    const auto found = sessions_.find(session);
    if (found == sessions_.end()) {
        status = BankStatus::unknown;
    } else if (const auto earlier = holds_.find(id); earlier != holds_.end()) {
        const Hold& hold = earlier->second;
        const bool repeat = hold.state == HoldState::held && hold.card == found->second && hold.amount == amount;
        status = repeat ? BankStatus::ok : BankStatus::conflict;
    } else if (balance(found->second) - held(found->second) < amount) {
        status = BankStatus::insufficient_funds;
    } else {
        holds_.emplace(id, Hold{found->second, amount});
    }
    return fail ? BankStatus::unavailable : status;
}

BankStatus FakeBank::commit(const TxnId& id) {
    bool applied = false;
    const bool fail = failing(BankCall::commit, applied);
    if (fail && !applied) return BankStatus::unavailable;

    BankStatus status = BankStatus::ok;
    const auto found = holds_.find(id);
    if (found == holds_.end()) {
        status = BankStatus::unknown;
    } else if (Hold& hold = found->second; hold.state == HoldState::released) {
        status = BankStatus::conflict;
    } else if (hold.state == HoldState::held) {
        accounts_.at(hold.card).balance = accounts_.at(hold.card).balance - hold.amount;
        hold.state = HoldState::committed;
    }
    return fail ? BankStatus::unavailable : status;
}

BankStatus FakeBank::release(const TxnId& id) {
    bool applied = false;
    const bool fail = failing(BankCall::release, applied);
    if (fail && !applied) return BankStatus::unavailable;

    BankStatus status = BankStatus::ok;
    // An id never seen gets a released entry too, so that a hold for it
    // that arrives later is refused.
    Hold& hold = holds_.try_emplace(id, Hold{"", Money{}, HoldState::released}).first->second;
    if (hold.state == HoldState::committed) {
        status = BankStatus::conflict;
    } else {
        hold.state = HoldState::released;
    }
    return fail ? BankStatus::unavailable : status;
}

}  // namespace atm
