#pragma once

// Step 2, the change: a customer can also pay by card. A card sale is a
// new state, AwaitingCard; the card is charged only once the item drops.

#include "card_payments.hpp"
#include "coins.hpp"
#include "dispenser.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace vending {

struct Slot {
    std::string product;
    std::int64_t price_cents = 0;
    int count = 0;
    bool jammed = false;  // out of order until the operator stocks it again
};

// [snippet:states]
// As in step 1, each state holds only the data that exists in it.
struct Idle {};  // door shut, nobody buying
struct HasCredit {
    Coins escrow;  // the customer's own coins, never empty in this state
};
// New in step 2: the customer chose a slot to pay by card and the machine
// waits for the card. It holds the slot's code, a plain string, rather than
// a pointer to the Slot: the slot is looked up again when the card comes.
// It has no coins, because a card sale takes none (FR-11).
struct AwaitingCard {
    std::string slot;  // chosen, in stock, and not jammed when chosen
};
struct Maintenance {};  // the door is open

// One more alternative in the variant. Every std::visit over State must now
// say what to do with an AwaitingCard, or it does not compile.
using State = std::variant<Idle, HasCredit, AwaitingCard, Maintenance>;
// [/snippet:states]

// [snippet:results]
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
    present_card,  // a card sale is waiting for the card
    declined,      // the provider refused; nothing was charged
    coins_inserted,  // a card sale was asked for with coins inside
    no_card_sale,    // a card was presented when none was asked for
};
// [/snippet:results]

struct SaleResult {
    SaleStatus status;
    Coins change;                 // coins to the tray when sold for coins
    std::int64_t price_cents = 0;  // the slot's price, when known
};

// [snippet:machine]
class VendingMachine {
public:
    // Starts with the door open, empty slots, and an empty coin box.
    // dispenser and cards are not owned and must outlive the machine.
    VendingMachine(const std::vector<std::string>& slot_codes, Dispenser& dispenser,
                   CardPayments& cards);

    // Customer, coins (UC-1, UC-2).
    bool insert(Coin coin);  // false: the coin is refused and drops to the tray
    SaleResult choose(const std::string& slot);
    Coins cancel();  // the inserted coins, exactly; ends a card sale too

    // Customer, card (UC-4).
    SaleResult choose_card(const std::string& slot);
    SaleResult present_card(const std::string& card_token);

    // Operator (UC-3). The door opens only when no customer is mid-sale.
    bool open_door();
    void close_door();  // throws std::logic_error if the door is not open
    void stock(const std::string& slot, std::string product, std::int64_t price_cents,
               int count);
    void load_coins(const Coins& coins);
    Coins take_coins(const Coins& coins);

    std::string display() const;
    std::int64_t credit_cents() const;
    Coins escrow() const;  // empty unless there is credit
    const Coins& coin_box() const { return box_; }
    const Slot& slot(const std::string& code) const;  // throws std::invalid_argument

private:
    State sell(const std::string& code, const Coins& escrow, SaleResult& result);
    State start_card_sale(const std::string& code, const State& otherwise, SaleResult& result);
    State pay_by_card(const AwaitingCard& sale, const std::string& token, SaleResult& result);
    Slot* find(const std::string& code);
    void require_door_open(const char* action) const;

    State state_ = Maintenance{};
    std::map<std::string, Slot> slots_;
    Coins box_;
    Dispenser& dispenser_;  // not owned
    CardPayments& cards_;   // not owned
};
// [/snippet:machine]

}  // namespace vending
