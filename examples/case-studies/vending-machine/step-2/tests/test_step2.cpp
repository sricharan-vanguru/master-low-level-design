// Step 2: card payment (AC-4.1 to AC-4.7), and coin sales still work.
#include "card_payments.hpp"
#include "coins.hpp"
#include "lld_test.hpp"
#include "machine.hpp"

#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vending;

namespace {

// [snippet:fakes]
// Both stand-ins write to one log, so a test can check the order of
// what happened at the card provider and at the motors.
// `using Log = ...` gives the type a short name: a list of lines of text.
using Log = std::vector<std::string>;

// Stands in for the motors. It reports a jam for the slots in `jams`, and
// throws if `broken` is set, as a motor controller that stopped answering
// would. Each release it runs is written to the log first.
// `final` means no class can derive from it. `explicit` stops a Log from
// turning into a FakeDispenser by accident. log_ is a reference: the log
// belongs to the test, which must keep it alive longer than the fake.
class FakeDispenser final : public Dispenser {
public:
    explicit FakeDispenser(Log& log) : log_(log) {}
    bool release(const std::string& slot) override {
        // A broken motor throws before logging, so a test can see that the
        // release never happened.
        if (broken) throw std::runtime_error("motor controller not responding");
        log_.push_back("release " + slot);
        return jams.count(slot) == 0;
    }
    std::set<std::string> jams;
    bool broken = false;

private:
    Log& log_;
};

// Approves every token except "declined"; throws for "offline".
// capture and cancel only write to the log, with the reservation's number.
class FakeCards final : public CardPayments {
public:
    explicit FakeCards(Log& log) : log_(log) {}
    // The token chooses the provider's answer, so each test picks its case
    // by the card it presents. Only a successful authorize is logged, so a
    // log line "authorize 150" means 1.50 really was reserved.
    std::optional<AuthorizationId> authorize(const std::string& token,
                                             std::int64_t cents) override {
        if (token == "offline") throw std::runtime_error("provider unreachable");
        if (token == "declined") return std::nullopt;  // an empty optional: declined
        log_.push_back("authorize " + std::to_string(cents));
        // ++last_ adds one first and then gives the new value, so the
        // first reservation is 1, the next 2, and so on.
        return AuthorizationId{++last_};
    }
    void capture(AuthorizationId id) noexcept override {
        log_.push_back("capture " + std::to_string(id.value));
    }
    void cancel(AuthorizationId id) noexcept override {
        log_.push_back("cancel " + std::to_string(id.value));
    }

private:
    Log& log_;
    std::uint64_t last_ = 0;
};
// [/snippet:fakes]

Coins coins(std::initializer_list<std::pair<Coin, int>> list) {
    Coins c;
    for (const auto& [coin, n] : list) c.add(coin, n);
    return c;
}

struct Rig {
    Log log;
    FakeDispenser motors{log};
    FakeCards cards{log};
    VendingMachine machine{{"A1", "A2", "B1"}, motors, cards};

    // A1 water 1.00 x 2, A2 juice 1.50 x 1, B1 crisps 1.40 x 3; door closed.
    explicit Rig(const Coins& box = Coins{}) {
        machine.stock("A1", "Water", 100, 2);
        machine.stock("A2", "Juice", 150, 1);
        machine.stock("B1", "Crisps", 140, 3);
        machine.load_coins(box);
        machine.close_door();
    }
};

}  // namespace

// [snippet:card-tests]
// Each test starts with `Rig rig;`. Rig is a small struct defined above
// (not shown) that holds one shared Log, the two fakes writing to it, and a
// machine using both, stocked as in step 1 (A1 water 1.00 x 2, A2 juice
// 1.50 x 1, B1 crisps 1.40 x 3) with the door closed. The members are
// created in the order they are written, so the log and the fakes exist
// before the machine that refers to them. rig.log is then the story of
// what happened at the provider and the motors, in order.
LLD_TEST(ac_4_1_a_card_sale_reserves_releases_then_captures) {
    Rig rig;
    const SaleResult chosen = rig.machine.choose_card("A2");
    LLD_CHECK(chosen.status == SaleStatus::present_card);
    LLD_CHECK_EQ(rig.machine.display(), std::string("PRESENT CARD 1.50"));
    LLD_CHECK(rig.log.empty());  // nothing is reserved until the card is presented

    const SaleResult r = rig.machine.present_card("card-1");
    LLD_CHECK(r.status == SaleStatus::sold);
    // The order is the point: reserve 1.50, drop the item, then take
    // reservation 1. Log({...}) builds the expected list to compare with.
    LLD_CHECK(rig.log == Log({"authorize 150", "release A2", "capture 1"}));
    LLD_CHECK_EQ(rig.machine.slot("A2").count, 0);
    LLD_CHECK(rig.machine.coin_box() == Coins{});  // no coins were involved
    LLD_CHECK_EQ(rig.machine.display(), std::string("INSERT COINS"));
}

// The fake declines the token "declined" without logging, so an empty log
// proves the motor never ran; the count is still 2 and the machine is idle.
LLD_TEST(ac_4_2_a_declined_card_releases_nothing) {
    Rig rig;
    rig.machine.choose_card("A1");
    LLD_CHECK(rig.machine.present_card("declined").status == SaleStatus::declined);
    LLD_CHECK(rig.log.empty());
    LLD_CHECK_EQ(rig.machine.slot("A1").count, 2);
    LLD_CHECK_EQ(rig.machine.display(), std::string("INSERT COINS"));
}

// B1 jams: the reservation is cancelled, never captured, the slot is out
// of order, and its count is unchanged.
LLD_TEST(ac_4_3_a_jam_cancels_the_reservation_and_never_captures) {
    Rig rig;
    rig.motors.jams.insert("B1");
    rig.machine.choose_card("B1");
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::jammed);
    LLD_CHECK(rig.log == Log({"authorize 140", "release B1", "cancel 1"}));
    LLD_CHECK(rig.machine.slot("B1").jammed);
    LLD_CHECK_EQ(rig.machine.slot("B1").count, 3);
    LLD_CHECK(rig.machine.choose_card("B1").status == SaleStatus::out_of_order);
}

// Cancel during a card sale returns no coins and ends it, so a card
// presented afterwards finds no sale, and the provider was never called.
LLD_TEST(ac_4_4_cancel_ends_a_card_sale_with_nothing_reserved) {
    Rig rig;
    rig.machine.choose_card("A1");
    LLD_CHECK(rig.machine.cancel() == Coins{});
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::no_card_sale);
    LLD_CHECK(rig.log.empty());
}

// During a card sale for A1: a coin is refused, the door stays shut, and
// pressing another slot button only shows A1's sale and price again.
LLD_TEST(ac_4_5_a_card_sale_takes_no_coins_and_keeps_the_door_shut) {
    Rig rig;
    rig.machine.choose_card("A1");
    LLD_CHECK(!rig.machine.insert(Coin::c100));
    LLD_CHECK_EQ(rig.machine.credit_cents(), 0);
    LLD_CHECK(!rig.machine.open_door());
    const SaleResult pressed = rig.machine.choose("B1");  // the card sale is still for A1
    LLD_CHECK(pressed.status == SaleStatus::present_card);
    // std::int64_t{100} so both sides have the same integer type.
    LLD_CHECK_EQ(pressed.price_cents, std::int64_t{100});
    LLD_CHECK_EQ(rig.machine.display(), std::string("PRESENT CARD 1.00"));
}

// With 0.50 inserted, choose_card is refused, the credit is kept, and
// cancel returns that very coin.
LLD_TEST(ac_4_6_with_coins_inside_a_card_sale_is_refused) {
    Rig rig;
    rig.machine.insert(Coin::c50);
    LLD_CHECK(rig.machine.choose_card("A1").status == SaleStatus::coins_inserted);
    LLD_CHECK_EQ(rig.machine.credit_cents(), 50);
    LLD_CHECK(rig.machine.cancel() == coins({{Coin::c50, 1}}));
}

// Choose A1, then the unknown Z9: the A1 sale (1.00) is kept. Then choose
// B1: it replaces A1, and the card pays 1.40 for B1.
LLD_TEST(ac_4_7_choosing_again_replaces_the_card_sale_and_bad_choices_keep_it) {
    Rig rig;
    rig.machine.choose_card("A1");
    LLD_CHECK(rig.machine.choose_card("Z9").status == SaleStatus::unknown_slot);
    LLD_CHECK_EQ(rig.machine.display(), std::string("PRESENT CARD 1.00"));  // still A1
    LLD_CHECK(rig.machine.choose_card("B1").status == SaleStatus::present_card);
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::sold);
    LLD_CHECK(rig.log == Log({"authorize 140", "release B1", "capture 1"}));
}

// A card in Idle, and then in HasCredit, does nothing: no provider call,
// and the 1.00 credit is untouched.
LLD_TEST(a_card_presented_when_none_was_asked_for_does_nothing) {
    Rig rig;
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::no_card_sale);
    rig.machine.insert(Coin::c100);
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::no_card_sale);
    LLD_CHECK_EQ(rig.machine.credit_cents(), 100);
    LLD_CHECK(rig.log.empty());
}
// [/snippet:card-tests]

// [snippet:failure-tests]
// The token "offline" makes the fake's authorize throw. The exception
// reaches the test, nothing was logged (nothing reserved, no motor), and the
// sale is still open: presenting a good card afterwards sells the item.
LLD_TEST(an_unreachable_provider_leaves_the_card_sale_open) {
    Rig rig;
    rig.machine.choose_card("A1");
    LLD_CHECK_THROWS(rig.machine.present_card("offline"), std::runtime_error);
    LLD_CHECK(rig.log.empty());
    LLD_CHECK_EQ(rig.machine.display(), std::string("PRESENT CARD 1.00"));
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::sold);
}

// The motor controller throws after 1.00 was reserved. pay_by_card's catch
// cancels reservation 1 and rethrows, so the log shows authorize then
// cancel, with no release line (the broken fake throws before logging) and
// no capture. The count is unchanged and the sale stays open.
LLD_TEST(a_motor_fault_after_authorizing_cancels_the_reservation) {
    Rig rig;
    rig.motors.broken = true;
    rig.machine.choose_card("A1");
    LLD_CHECK_THROWS(rig.machine.present_card("card-1"), std::runtime_error);
    LLD_CHECK(rig.log == Log({"authorize 100", "cancel 1"}));
    LLD_CHECK_EQ(rig.machine.slot("A1").count, 2);
    LLD_CHECK_EQ(rig.machine.display(), std::string("PRESENT CARD 1.00"));
}
// [/snippet:failure-tests]

// Step 1 behaviour, unchanged by the card.
LLD_TEST(coin_sales_still_pay_exact_change) {
    Rig rig(coins({{Coin::c50, 1}, {Coin::c20, 3}}));
    rig.machine.insert(Coin::c200);
    const SaleResult r = rig.machine.choose("B1");
    LLD_CHECK(r.status == SaleStatus::sold);
    LLD_CHECK(r.change == coins({{Coin::c20, 3}}));
    LLD_CHECK(rig.log == Log({"release B1"}));
}

LLD_TEST(coin_cancel_and_door_rules_still_hold) {
    Rig rig;
    rig.machine.insert(Coin::c20);
    rig.machine.insert(Coin::c10);
    LLD_CHECK(!rig.machine.open_door());
    LLD_CHECK(rig.machine.cancel() == coins({{Coin::c20, 1}, {Coin::c10, 1}}));
    LLD_CHECK(rig.machine.open_door());
    LLD_CHECK(!rig.machine.insert(Coin::c100));
    LLD_CHECK(rig.machine.choose_card("A1").status == SaleStatus::unavailable);
    LLD_CHECK(rig.machine.present_card("card-1").status == SaleStatus::no_card_sale);
}
