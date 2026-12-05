#include "machine.hpp"

#include <optional>
#include <stdexcept>
#include <utility>

namespace vending {

namespace {

// A set of lambdas as one callable; the deduction guide is needed by
// Clang 14, which cannot deduce F... from the braces without it.
template <typename... F>
struct Overloaded : F... {
    using F::operator()...;
};
template <typename... F>
Overloaded(F...) -> Overloaded<F...>;

}  // namespace

VendingMachine::VendingMachine(const std::vector<std::string>& slot_codes, Dispenser& dispenser,
                               CardPayments& cards)
    : dispenser_(dispenser), cards_(cards) {
    if (slot_codes.empty()) throw std::invalid_argument("a machine needs at least one slot");
    for (const std::string& code : slot_codes) {
        if (!slots_.emplace(code, Slot{}).second) {
            throw std::invalid_argument("slot " + code + " appears twice");
        }
    }
}

// [snippet:insert]
// Every customer action is a visit over the state, so each state must
// say what the action means in it. The visitor reads the current state
// and returns the next one; state_ is assigned only after the visit has
// finished, so no visitor replaces the object it is reading.
// std::visit calls the lambda in the Overloaded set whose parameter matches
// the state now held; step 1 explains the pieces. Step 2 adds one lambda,
// for AwaitingCard; without it this function would not compile.
bool VendingMachine::insert(Coin coin) {
    bool accepted = true;  // set to false by the lambdas that refuse the coin
    state_ = std::visit(Overloaded{
                            [&](const Idle&) -> State {
                                // The first coin starts a new credit.
                                Coins escrow;
                                escrow.add(coin);
                                return HasCredit{escrow};
                            },
                            [&](const HasCredit& now) -> State {
                                // A copy of the credit with one more coin.
                                HasCredit next = now;
                                next.escrow.add(coin);
                                return next;
                            },
                            [&](const AwaitingCard& now) -> State {
                                accepted = false;  // a card sale takes no coins
                                return now;  // the card sale goes on, unchanged
                            },
                            [&](const Maintenance&) -> State {
                                accepted = false;
                                return Maintenance{};
                            },
                        },
                        state_);
    return accepted;
}
// [/snippet:insert]

// [snippet:choose]
SaleResult VendingMachine::choose(const std::string& code) {
    SaleResult result{SaleStatus::no_credit, {}, 0};
    state_ = std::visit(Overloaded{
                            [&](const Idle&) -> State {
                                if (const Slot* s = find(code)) result.price_cents = s->price_cents;
                                return Idle{};
                            },
                            [&](const HasCredit& now) -> State {
                                return sell(code, now.escrow, result);
                            },
                            [&](const AwaitingCard& now) -> State {
                                // A card sale is waiting: say so, with its
                                // price. To buy something else, choose_card.
                                result.status = SaleStatus::present_card;
                                result.price_cents = slot(now.slot).price_cents;
                                return now;
                            },
                            [&](const Maintenance&) -> State {
                                result.status = SaleStatus::unavailable;
                                return Maintenance{};
                            },
                        },
                        state_);
    return result;
}
// [/snippet:choose]

// [snippet:choose-card]
// The customer pressed "pay by card" and a slot button. If the slot can
// sell, the machine moves to AwaitingCard and shows "PRESENT CARD" with the
// price; nothing is reserved on any card yet. Returns present_card on
// success, or the reason it was refused: coins_inserted, unavailable (door
// open), or, from start_card_sale, unknown_slot, out_of_order, or sold_out.
SaleResult VendingMachine::choose_card(const std::string& code) {
    // Assume success; the refusing branches overwrite the status.
    SaleResult result{SaleStatus::present_card, {}, 0};
    state_ = std::visit(Overloaded{
                            [&](const Idle& now) -> State {
                                // now (an Idle) becomes the State to keep if
                                // the slot cannot sell.
                                return start_card_sale(code, now, result);
                            },
                            [&](const HasCredit& now) -> State {
                                result.status = SaleStatus::coins_inserted;
                                return now;  // pay with the coins, or cancel first
                            },
                            [&](const AwaitingCard& now) -> State {
                                return start_card_sale(code, now, result);  // a new choice
                            },
                            [&](const Maintenance&) -> State {
                                result.status = SaleStatus::unavailable;
                                return Maintenance{};
                            },
                        },
                        state_);
    return result;
}

// The checks shared by the Idle and AwaitingCard branches: the same three
// checks as the start of a coin sale (slot exists, not jammed, in stock),
// without the credit and change checks, which do not apply to a card.
// In:  the slot code; otherwise, the state to stay in if a check fails
//      (Idle, or the current card sale, so a bad choice keeps it, AC-4.7);
//      result, which gets the status and the price.
// Out: AwaitingCard for the slot if every check passes, else otherwise.
// `const State& otherwise` accepts an Idle or an AwaitingCard: each turns
// into a temporary State holding a copy of it, so returning otherwise
// returns a copy, never a reference into state_.
State VendingMachine::start_card_sale(const std::string& code, const State& otherwise,
                                      SaleResult& result) {
    const Slot* slot = find(code);
    if (slot == nullptr) {
        result.status = SaleStatus::unknown_slot;
        return otherwise;
    }
    result.price_cents = slot->price_cents;
    if (slot->jammed) {
        result.status = SaleStatus::out_of_order;
        return otherwise;
    }
    if (slot->count == 0) {
        result.status = SaleStatus::sold_out;
        return otherwise;
    }
    // A new card sale for this slot. From AwaitingCard this replaces the
    // earlier choice; nothing had been reserved for it, so nothing is lost.
    return AwaitingCard{code};
}
// [/snippet:choose-card]

// [snippet:present-card]
// The customer held a card to the reader; card_token is what the reader
// passes on. Only AwaitingCard has a sale to pay for. In every other state
// nothing happens and the answer is no_card_sale.
// Exceptions from the provider or the motor pass straight through to the
// caller. std::visit then never returns, so the assignment to state_ never
// happens and the machine stays in AwaitingCard.
SaleResult VendingMachine::present_card(const std::string& card_token) {
    SaleResult result{SaleStatus::no_card_sale, {}, 0};
    state_ = std::visit(Overloaded{
                            [](const Idle&) -> State { return Idle{}; },
                            [](const HasCredit& now) -> State { return now; },  // keep the credit
                            [&](const AwaitingCard& now) -> State {
                                return pay_by_card(now, card_token, result);
                            },
                            [](const Maintenance&) -> State { return Maintenance{}; },
                        },
                        state_);
    return result;
}

// The card sale itself: reserve the price, run the motor, then take the
// money if the item dropped or release the reservation if it did not.
// sale is a reference into state_; it stays valid because nothing here
// assigns to state_ (present_card does that after the visit).
// Out: Idle after sold, declined, or jammed. An exception from authorize or
// release goes on to the caller; for release, the reservation is cancelled
// first.
State VendingMachine::pay_by_card(const AwaitingCard& sale, const std::string& token,
                                  SaleResult& result) {
    // The slot was in stock when chosen, and nothing can change it since:
    // stocking needs the door open, and the door stays shut during a sale.
    // at() finds the slot by its code (it would throw std::out_of_range for
    // a missing one, but every code in an AwaitingCard was found in slots_).
    Slot& slot = slots_.at(sale.slot);
    result.price_cents = slot.price_cents;

    // Reserve, release, then take: the customer pays only for an item
    // that dropped. If authorize throws, nothing is reserved and the sale
    // stays open, so the customer can present the card again.
    // Step 1, reserve. hold is empty if the card was declined.
    const std::optional<AuthorizationId> hold = cards_.authorize(token, slot.price_cents);
    if (!hold) {  // declined: nothing reserved, nothing released
        result.status = SaleStatus::declined;
        return Idle{};
    }
    // Step 2, release the item. The money is now reserved, so if the motor
    // controller throws, the reservation must be cancelled before the
    // exception goes on. catch (...) catches an exception of any type, and
    // a bare `throw;` sends that same exception on to the caller.
    bool dropped = false;
    try {
        dropped = dispenser_.release(sale.slot);
    } catch (...) {
        cards_.cancel(*hold);  // the money must not stay reserved
        throw;
    }
    // Step 3, take the money or give it back.
    if (!dropped) {  // jammed: mark the slot, release the reservation
        slot.jammed = true;
        cards_.cancel(*hold);
        result.status = SaleStatus::jammed;
        return Idle{};
    }
    --slot.count;
    cards_.capture(*hold);  // noexcept: the item is already in the tray
    result.status = SaleStatus::sold;
    return Idle{};
}
// [/snippet:present-card]

// [snippet:sell]
State VendingMachine::sell(const std::string& code, const Coins& escrow, SaleResult& result) {
    const HasCredit unchanged{escrow};
    Slot* slot = find(code);
    if (slot == nullptr) {
        result.status = SaleStatus::unknown_slot;
        return unchanged;
    }
    result.price_cents = slot->price_cents;
    if (slot->jammed) {
        result.status = SaleStatus::out_of_order;
        return unchanged;
    }
    if (slot->count == 0) {
        result.status = SaleStatus::sold_out;
        return unchanged;
    }
    const std::int64_t credit = escrow.total_cents();
    if (credit < slot->price_cents) {
        result.status = SaleStatus::not_enough_credit;
        return unchanged;
    }

    // Plan the change from every coin the machine would hold after the
    // sale, the customer's included. Nothing has changed yet.
    Coins pool = box_;
    pool.add(escrow);
    const std::optional<Coins> change = make_change(credit - slot->price_cents, pool);
    if (!change) {
        result.status = SaleStatus::no_change;
        return unchanged;
    }

    // The one step that can fail is the motor, so it comes before any
    // money moves. A jam leaves the coins where they were.
    if (!dispenser_.release(code)) {
        slot->jammed = true;
        result.status = SaleStatus::jammed;
        return unchanged;
    }

    // From here nothing can fail: the change was found in pool.
    --slot->count;
    pool.remove(*change);
    box_ = pool;
    result.status = SaleStatus::sold;
    result.change = *change;
    return Idle{};
}
// [/snippet:sell]

// [snippet:cancel]
Coins VendingMachine::cancel() {
    Coins returned;
    state_ = std::visit(Overloaded{
                            [](const Idle&) -> State { return Idle{}; },
                            [&](const HasCredit& now) -> State {
                                returned = now.escrow;  // the same coins, not their value
                                return Idle{};
                            },
                            [](const AwaitingCard&) -> State {
                                return Idle{};  // nothing was reserved yet
                            },
                            [](const Maintenance&) -> State { return Maintenance{}; },
                        },
                        state_);
    return returned;
}
// [/snippet:cancel]

// [snippet:door]
bool VendingMachine::open_door() {
    bool opened = true;
    state_ = std::visit(Overloaded{
                            [](const Idle&) -> State { return Maintenance{}; },
                            [&](const HasCredit& now) -> State {
                                opened = false;  // INV-3: never open with a customer's coins inside
                                return now;
                            },
                            [&](const AwaitingCard& now) -> State {
                                opened = false;  // INV-3: nor during a card sale
                                return now;
                            },
                            [](const Maintenance&) -> State { return Maintenance{}; },
                        },
                        state_);
    return opened;
}

void VendingMachine::close_door() {
    require_door_open("closing the door");
    state_ = Idle{};
}
// [/snippet:door]

void VendingMachine::stock(const std::string& code, std::string product, std::int64_t price_cents,
                           int count) {
    require_door_open("stocking");
    Slot* slot = find(code);
    if (slot == nullptr) throw std::invalid_argument("no slot " + code);
    // The smallest coin is 0.10, so any other price could never be paid exactly.
    if (price_cents <= 0 || price_cents % value_cents(Coin::c10) != 0) {
        throw std::invalid_argument("price must be a positive multiple of 0.10");
    }
    if (count < 0) throw std::invalid_argument("count cannot be negative");
    *slot = Slot{std::move(product), price_cents, count, false};
}

void VendingMachine::load_coins(const Coins& coins) {
    require_door_open("loading coins");
    box_.add(coins);
}

Coins VendingMachine::take_coins(const Coins& coins) {
    require_door_open("taking coins");
    box_.remove(coins);
    return coins;
}

std::string VendingMachine::display() const {
    return std::visit(Overloaded{
                          [](const Idle&) -> std::string { return "INSERT COINS"; },
                          [](const HasCredit& now) -> std::string {
                              return "CREDIT " + format_cents(now.escrow.total_cents());
                          },
                          [this](const AwaitingCard& now) -> std::string {
                              return "PRESENT CARD " + format_cents(slot(now.slot).price_cents);
                          },
                          [](const Maintenance&) -> std::string { return "SERVICE"; },
                      },
                      state_);
}

Coins VendingMachine::escrow() const {
    if (const auto* credit = std::get_if<HasCredit>(&state_)) return credit->escrow;
    return {};
}

std::int64_t VendingMachine::credit_cents() const { return escrow().total_cents(); }

const Slot& VendingMachine::slot(const std::string& code) const {
    const auto it = slots_.find(code);
    if (it == slots_.end()) throw std::invalid_argument("no slot " + code);
    return it->second;
}

Slot* VendingMachine::find(const std::string& code) {
    const auto it = slots_.find(code);
    return it == slots_.end() ? nullptr : &it->second;
}

void VendingMachine::require_door_open(const char* action) const {
    if (!std::holds_alternative<Maintenance>(state_)) {
        throw std::logic_error(std::string(action) + " needs the door open");
    }
}

}  // namespace vending
