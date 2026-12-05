#include "fake_bank.hpp"

#include <stdexcept>
#include <utility>

namespace atm {

void FakeBank::open_account(const std::string& card, std::string pin, Money balance, Money daily_limit) {
    if (!accounts_.try_emplace(card, Account{std::move(pin), balance, daily_limit}).second) {
        throw std::invalid_argument("account opened twice");
    }
}

Money FakeBank::held(const std::string& card) const {
    Money total;
    for (const auto& [id, hold] : holds_) {
        if (hold.card == card && !hold.deposit && hold.state == HoldState::held) total = total + hold.amount;
    }
    return total;
}

Money FakeBank::expected(const std::string& card) const {
    Money total;
    for (const auto& [id, hold] : holds_) {
        if (hold.card == card && hold.deposit && hold.state == HoldState::held) total = total + hold.amount;
    }
    return total;
}

Money FakeBank::taken_today(const std::string& card) const {
    Money total;
    for (const auto& [id, hold] : holds_) {
        if (hold.card == card && !hold.deposit && hold.state != HoldState::released && hold.day == today()) {
            total = total + hold.amount;
        }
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
    const std::string& card = found->second;
    const Money left = accounts_.at(card).daily_limit - taken_today(card);
    return {BankStatus::ok, balance(card) - held(card), left < Money{} ? Money{} : left};
}

BankStatus FakeBank::hold(const std::string& session, const TxnId& id, Money amount) {
    return reserve(BankCall::hold, session, id, amount, false);
}

BankStatus FakeBank::expect(const std::string& session, const TxnId& id, Money amount) {
    return reserve(BankCall::expect, session, id, amount, true);
}

BankStatus FakeBank::reserve(BankCall call, const std::string& session, const TxnId& id, Money amount, bool deposit) {
    if (amount <= Money{}) throw std::invalid_argument("a hold or a deposit must be for more than zero");
    bool applied = false;
    const bool fail = failing(call, applied);
    if (fail && !applied) return BankStatus::unavailable;


    BankStatus status = BankStatus::ok;
    const auto found = sessions_.find(session);
    if (found == sessions_.end()) {
        status = BankStatus::unknown;
    } else if (const auto earlier = holds_.find(id); earlier != holds_.end()) {
        const Hold& hold = earlier->second;
        const bool repeat = hold.state == HoldState::held && hold.deposit == deposit && hold.card == found->second &&
                            hold.amount == amount;
        status = repeat ? BankStatus::ok : BankStatus::conflict;
    } else if (!deposit && balance(found->second) - held(found->second) < amount) {
        status = BankStatus::insufficient_funds;
    } else if (!deposit && taken_today(found->second) + amount > accounts_.at(found->second).daily_limit) {
        status = BankStatus::limit_exceeded;
    } else {
        holds_.emplace(id, Hold{found->second, amount, HoldState::held, deposit, today()});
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
        Money& funds = accounts_.at(hold.card).balance;
        funds = hold.deposit ? funds + hold.amount : funds - hold.amount;
        hold.state = HoldState::committed;
    }
    return fail ? BankStatus::unavailable : status;
}

BankStatus FakeBank::release(const TxnId& id) {
    bool applied = false;
    const bool fail = failing(BankCall::release, applied);
    if (fail && !applied) return BankStatus::unavailable;

    BankStatus status = BankStatus::ok;
    // An id never seen gets a released entry too, so that a hold or an
    // expected deposit for it that arrives later is refused.
    Hold& hold = holds_.try_emplace(id, Hold{"", Money{}, HoldState::released}).first->second;
    if (hold.state == HoldState::committed) {
        status = BankStatus::conflict;
    } else {
        hold.state = HoldState::released;
    }
    return fail ? BankStatus::unavailable : status;
}

}  // namespace atm
