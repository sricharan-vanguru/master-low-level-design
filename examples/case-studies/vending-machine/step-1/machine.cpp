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

VendingMachine::VendingMachine(const std::vector<std::string>& slot_codes, Dispenser& dispenser)
    : dispenser_(dispenser) {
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
//
// How the pieces fit: std::visit(visitor, state_) looks at which
// alternative state_ holds right now and calls the visitor with it. Here
// the visitor is an Overloaded{...}: a small helper defined at the top of
// this file that bundles several lambdas into one object, so std::visit
// calls the lambda whose parameter type matches (Idle, HasCredit, or
// Maintenance). If a state had no lambda, the call would not compile.
// Each lambda returns the next State, and that return value is what gets
// assigned to state_.
//
// insert: a coin dropped into the slot. Returns true if it is kept as
// credit, false if it is refused (it falls back to the tray).
bool VendingMachine::insert(Coin coin) {
    bool accepted = true;  // the lambdas below set it to false to refuse
    state_ = std::visit(Overloaded{
                            // [&] lets a lambda use coin and accepted from
                            // this function, by reference.
                            [&](const Idle&) -> State {
                                // The first coin: start a new credit with it.
                                Coins escrow;
                                escrow.add(coin);
                                return HasCredit{escrow};
                            },
                            [&](const HasCredit& now) -> State {
                                // More credit: a copy of the current state
                                // with one more coin. now is not changed.
                                HasCredit next = now;
                                next.escrow.add(coin);
                                return next;
                            },
                            [&](const Maintenance&) -> State {
                                accepted = false;  // the door is open: refuse it
                                return Maintenance{};  // and stay in Maintenance
                            },
                        },
                        state_);
    return accepted;
}
// [/snippet:insert]

// [snippet:choose]
// choose: the customer pressed a slot button, such as "B1". Returns what
// happened as a SaleResult. Like insert, it is one visit: each state says
// what pressing a button means in it, and returns the next state.
SaleResult VendingMachine::choose(const std::string& code) {
    // Start with "no credit, no change, price 0"; the lambdas fill in the
    // parts that apply. The `{}` in the middle is an empty Coins.
    SaleResult result{SaleStatus::no_credit, {}, 0};
    state_ = std::visit(Overloaded{
                            [&](const Idle&) -> State {
                                // No coins yet: the status stays no_credit,
                                // and the price is filled in when the slot
                                // exists, so the display can show it. find
                                // gives nullptr for an unknown code, and the
                                // `if (... s = find(code))` runs only when it
                                // found one.
                                if (const Slot* s = find(code)) result.price_cents = s->price_cents;
                                return Idle{};
                            },
                            [&](const HasCredit& now) -> State {
                                // There is credit: try to sell. sell fills in
                                // result and returns the next state. now.escrow
                                // is a reference into state_, still valid
                                // because sell never assigns to state_.
                                return sell(code, now.escrow, result);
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

// [snippet:sell]
// Tries to sell the item in slot `code` to a customer whose inserted coins
// are `escrow`. Called by choose only in the HasCredit state.
// In:  the slot code, the inserted coins (read only), and result, which
//      sell fills in (status, price, change) for choose to return.
// Out: the next state. Idle after a sale; otherwise HasCredit with the same
//      coins, so a refused sale keeps the customer's credit.
// The order is "check, plan, drop, commit": every check and the change
// plan come first and change nothing; then the motor, the only step that
// can fail; then the money moves, in steps that cannot fail.
State VendingMachine::sell(const std::string& code, const Coins& escrow, SaleResult& result) {
    // The state to return on every refusal: the same credit as before.
    const HasCredit unchanged{escrow};
    // A pointer into slots_, or nullptr if there is no slot with that code.
    // A pointer rather than a copy, because a sale or a jam changes the slot.
    Slot* slot = find(code);
    if (slot == nullptr) {
        result.status = SaleStatus::unknown_slot;
        return unchanged;
    }
    result.price_cents = slot->price_cents;  // known from here on, even if refused
    if (slot->jammed) {
        result.status = SaleStatus::out_of_order;
        return unchanged;
    }
    if (slot->count == 0) {
        result.status = SaleStatus::sold_out;
        return unchanged;
    }
    const std::int64_t credit = escrow.total_cents();  // e.g. 200 for one 2.00 coin
    if (credit < slot->price_cents) {
        result.status = SaleStatus::not_enough_credit;
        return unchanged;
    }

    // Plan the change from every coin the machine would hold after the
    // sale, the customer's included. Nothing has changed yet.
    // pool is a copy: box_ itself is not touched until the commit below.
    Coins pool = box_;
    pool.add(escrow);
    // The change owed is the credit minus the price, 0 for exact money.
    // make_change gives an empty optional if those coins cannot pay it.
    const std::optional<Coins> change = make_change(credit - slot->price_cents, pool);
    if (!change) {  // an empty optional converts to false
        result.status = SaleStatus::no_change;
        return unchanged;
    }

    // The one step that can fail is the motor, so it comes before any
    // money moves. A jam leaves the coins where they were.
    if (!dispenser_.release(code)) {
        // Jammed. The one thing that changes is the slot's flag, so nobody
        // else pays for the stuck item; the count stays, since the item is
        // still in the slot.
        slot->jammed = true;
        result.status = SaleStatus::jammed;
        return unchanged;
    }

    // From here nothing can fail: the change was found in pool.
    --slot->count;         // one item fewer in the slot
    // *change reads the Coins inside the optional (it is known to hold one).
    // remove cannot throw: pool contains the change, because make_change
    // chose it from pool.
    pool.remove(*change);
    // The box is now its old coins plus the customer's, minus the change:
    // it has gained exactly the price (INV-2).
    box_ = pool;
    result.status = SaleStatus::sold;
    result.change = *change;  // the coins that drop into the tray
    // Idle: the customer's coins are now in box_, so the HasCredit state and
    // its escrow are gone.
    return Idle{};
}
// [/snippet:sell]

// [snippet:cancel]
// The customer pressed cancel. Returns the coins that go back to the tray:
// with credit, exactly the coins they inserted; otherwise none. It never
// throws and never fails; in Idle and Maintenance it changes nothing.
Coins VendingMachine::cancel() {
    Coins returned;  // empty unless the HasCredit branch fills it
    state_ = std::visit(Overloaded{
                            // [] captures nothing: these two lambdas need
                            // nothing from the function, they only return.
                            [](const Idle&) -> State { return Idle{}; },
                            [&](const HasCredit& now) -> State {
                                returned = now.escrow;  // the same coins, not their value
                                // A copy was taken just above, so replacing
                                // HasCredit (and its escrow) loses nothing.
                                return Idle{};
                            },
                            [](const Maintenance&) -> State { return Maintenance{}; },
                        },
                        state_);
    return returned;
}
// [/snippet:cancel]

// [snippet:door]
// The operator tries to open the door. Returns true if it is now open (or
// was already), false if it stays shut because a customer has credit.
bool VendingMachine::open_door() {
    bool opened = true;
    state_ = std::visit(Overloaded{
                            [](const Idle&) -> State { return Maintenance{}; },
                            [&](const HasCredit& now) -> State {
                                opened = false;  // INV-3: never open with a customer's coins inside
                                return now;  // a copy of the current state: nothing changes
                            },
                            [](const Maintenance&) -> State { return Maintenance{}; },
                        },
                        state_);
    return opened;
}

// Closing is not a visit: it means one thing, and only in Maintenance.
// Closing a door that is not open is a bug in the caller, so it throws
// std::logic_error (require_door_open checks with
// std::holds_alternative<Maintenance>). Otherwise the machine is Idle.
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
