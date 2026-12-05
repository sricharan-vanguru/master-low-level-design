#pragma once

// Step 1: a coin-only vending machine. Customers insert coins, choose a
// slot, and get the item and their change, or cancel and get their own
// coins back. The operator opens the door to stock slots and coins.

#include "coins.hpp"
#include "dispenser.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace vending {

// [snippet:slot]
struct Slot {
    std::string product;
    std::int64_t price_cents = 0;
    int count = 0;
    bool jammed = false;  // out of order until the operator stocks it again
};
// [/snippet:slot]

// [snippet:states]
// Each state holds only the data that exists in it. The inserted coins
// exist only while there is credit, so only HasCredit has them.
// Idle: door shut, no coins inserted, waiting for a customer.
struct Idle {};
// HasCredit: a customer has inserted coins and not yet bought or cancelled.
// "Escrow" means money held aside for someone until a deal completes: these
// coins are not in the coin box yet, so cancel can hand back these exact coins.
struct HasCredit {
    Coins escrow;  // the customer's own coins, never empty in this state
};
struct Maintenance {};  // the door is open

// std::variant<Idle, HasCredit, Maintenance> holds exactly one of the three
// at any moment, and knows which one. Moving to another state means
// assigning a different alternative, which destroys the old one with its
// data: leaving HasCredit throws away its escrow. So "the door is open and
// a customer has coins inside" cannot even be written down.
using State = std::variant<Idle, HasCredit, Maintenance>;
// [/snippet:states]

// [snippet:results]
// Every answer choose can give. Expected outcomes (not enough credit, sold
// out) are values the caller shows on the display, not exceptions: a
// customer pressing the wrong button is normal, not a bug.
enum class SaleStatus {
    sold,
    no_credit,          // a slot was chosen before any coin
    not_enough_credit,  // price_cents says how much the item costs
    unknown_slot,
    sold_out,
    out_of_order,  // the slot jammed earlier
    no_change,     // the machine cannot pay the change exactly
    jammed,        // the item did not drop; nothing was charged
    unavailable,   // the door is open
};

// What choose returns: the status, plus the change and price when they
// mean something. Plain data, returned by value.
struct SaleResult {
    SaleStatus status;
    Coins change;                 // coins to the tray when sold
    std::int64_t price_cents = 0;  // the slot's price, when known
};
// [/snippet:results]

// [snippet:machine]
class VendingMachine {
public:
    // Starts with the door open, empty slots, and an empty coin box.
    // dispenser is not owned and must outlive the machine.
    VendingMachine(const std::vector<std::string>& slot_codes, Dispenser& dispenser);

    // Customer (UC-1, UC-2).
    bool insert(Coin coin);  // false: the coin is refused and drops to the tray
    SaleResult choose(const std::string& slot);
    Coins cancel();  // the inserted coins, exactly; none if there is no credit

    // Operator (UC-3). The door opens only when no credit is pending.
    bool open_door();
    void close_door();  // throws std::logic_error if the door is not open
    // These throw std::logic_error unless the door is open, and
    // std::invalid_argument for an unknown slot or a bad price or count.
    void stock(const std::string& slot, std::string product, std::int64_t price_cents,
               int count);
    void load_coins(const Coins& coins);
    Coins take_coins(const Coins& coins);  // throws std::logic_error if not in the box

    std::string display() const;
    std::int64_t credit_cents() const;
    Coins escrow() const;  // empty unless there is credit
    const Coins& coin_box() const { return box_; }
    const Slot& slot(const std::string& code) const;  // throws std::invalid_argument

private:
    State sell(const std::string& code, const Coins& escrow, SaleResult& result);
    Slot* find(const std::string& code);
    void require_door_open(const char* action) const;

    State state_ = Maintenance{};
    std::map<std::string, Slot> slots_;
    Coins box_;              // coins the machine owns; change is paid from here
    Dispenser& dispenser_;  // not owned
};
// [/snippet:machine]

}  // namespace vending
