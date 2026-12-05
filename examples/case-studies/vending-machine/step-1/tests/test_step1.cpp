// Step 1: coins, change, sales, cancel, jams, and the door.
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

// Stands in for the motors. Jams on the slots in `jams`; counts releases.
class FakeDispenser final : public Dispenser {
public:
    bool release(const std::string& slot) override {
        ++releases;
        return jams.count(slot) == 0;
    }
    std::set<std::string> jams;
    int releases = 0;
};

Coins coins(std::initializer_list<std::pair<Coin, int>> list) {
    Coins c;
    for (const auto& [coin, n] : list) c.add(coin, n);
    return c;
}

// A1 water 1.00 x 2, A2 juice 1.50 x 1, B1 crisps 1.40 x 3; door closed.
VendingMachine stocked(Dispenser& dispenser, const Coins& box) {
    VendingMachine m({"A1", "A2", "B1"}, dispenser);
    m.stock("A1", "Water", 100, 2);
    m.stock("A2", "Juice", 150, 1);
    m.stock("B1", "Crisps", 140, 3);
    m.load_coins(box);
    m.close_door();
    return m;
}

}  // namespace

// [snippet:change-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(a, b) does the same for a == b and
// prints both values when they differ; LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type of exception. They come from
// the site's small test header, lld_test.hpp.
//
// coins({{Coin::c50, 1}, {Coin::c20, 3}}) is a helper defined above these
// tests (not shown): it builds a Coins from pairs of (coin, how many), here
// one 0.50 and three 0.20. Names start with the acceptance criterion they
// check, so ac_1_7 is AC-1.7.
LLD_TEST(ac_1_7_change_is_found_where_largest_first_without_backing_off_fails) {
    // 0.60 from one 0.50 and three 0.20: taking the 0.50 first leaves
    // 0.10, which no coin pays. Backing off finds 3 x 0.20.
    const Coins box = coins({{Coin::c50, 1}, {Coin::c20, 3}});
    LLD_CHECK(make_change(60, box) == coins({{Coin::c20, 3}}));
}

LLD_TEST(change_prefers_larger_coins_when_both_work) {
    // 0.60 can be 3 x 0.20 or 0.50 + 0.10. The search tries the 0.50 first,
    // so it must answer 0.50 + 0.10.
    const Coins box = coins({{Coin::c50, 1}, {Coin::c20, 3}, {Coin::c10, 1}});
    LLD_CHECK(make_change(60, box) == coins({{Coin::c50, 1}, {Coin::c10, 1}}));
}

LLD_TEST(change_is_nothing_when_no_combination_adds_up) {
    // has_value() is false for an empty optional: "no change possible".
    LLD_CHECK(!make_change(30, coins({{Coin::c20, 5}})).has_value());  // 0.20s cannot make 0.30
    LLD_CHECK(!make_change(500, coins({{Coin::c200, 2}})).has_value());  // 4.00 is not enough
    // Owing nothing is not a failure: the answer is an empty handful.
    // Comparing an optional with a Coins compares the value inside it.
    LLD_CHECK(make_change(0, Coins{}) == Coins{});
    LLD_CHECK_THROWS(make_change(-10, Coins{}), std::invalid_argument);
}

// One test, 101 amounts: 0.00, 0.10, ... 10.00. For each, there must be an
// answer, it must add up exactly, and every coin in it must be in the box.
LLD_TEST(change_over_many_coins_is_exact) {
    const Coins box = coins({{Coin::c10, 40}, {Coin::c20, 40}, {Coin::c50, 40}, {Coin::c100, 40}});
    for (std::int64_t owed = 0; owed <= 1000; owed += 10) {
        const std::optional<Coins> change = make_change(owed, box);
        // change-> and *change reach the Coins inside the optional; the
        // has_value() check comes first, and && stops at the first false.
        LLD_CHECK(change.has_value() && change->total_cents() == owed && box.contains(*change));
    }
}
// [/snippet:change-tests]

// [snippet:sale-tests]
// Every sale test starts the same way. FakeDispenser (defined above, not
// shown) stands in for the motors: it reports a jam for the slots in its
// `jams` set and counts its calls in `releases`. stocked(motors, box)
// returns a machine with A1 water 1.00 x 2, A2 juice 1.50 x 1, and B1
// crisps 1.40 x 3, with `box` as its coins and the door closed.
LLD_TEST(ac_1_1_and_1_2_coins_add_credit_and_a_sale_pays_exact_change) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, coins({{Coin::c50, 1}, {Coin::c20, 3}}));
    // std::string("...") makes both sides strings, so == compares the text.
    LLD_CHECK_EQ(m.display(), std::string("INSERT COINS"));
    LLD_CHECK(m.insert(Coin::c200));
    LLD_CHECK_EQ(m.display(), std::string("CREDIT 2.00"));

    const std::int64_t box_before = m.coin_box().total_cents();
    const SaleResult r = m.choose("B1");  // 2.00 for 1.40: 0.60 owed
    LLD_CHECK(r.status == SaleStatus::sold);
    LLD_CHECK(r.change == coins({{Coin::c20, 3}}));
    LLD_CHECK_EQ(m.coin_box().total_cents() - box_before, 140);  // the box gains the price
    LLD_CHECK_EQ(m.slot("B1").count, 2);
    LLD_CHECK_EQ(m.credit_cents(), 0);
    LLD_CHECK_EQ(m.display(), std::string("INSERT COINS"));
}

// A refused sale leaves the credit as it was, and the customer can add
// coins and try again. releases == 1 proves the motor ran only once.
LLD_TEST(ac_1_3_not_enough_credit_shows_the_price_and_keeps_the_credit) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, Coins{});
    m.insert(Coin::c100);
    const SaleResult r = m.choose("A2");
    LLD_CHECK(r.status == SaleStatus::not_enough_credit);
    LLD_CHECK_EQ(r.price_cents, 150);
    LLD_CHECK_EQ(m.credit_cents(), 100);
    m.insert(Coin::c50);
    LLD_CHECK(m.choose("A2").status == SaleStatus::sold);
    LLD_CHECK_EQ(motors.releases, 1);
}

LLD_TEST(ac_1_4_unknown_and_sold_out_slots_keep_the_credit) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, Coins{});
    m.insert(Coin::c100);
    m.insert(Coin::c50);
    LLD_CHECK(m.choose("Z9").status == SaleStatus::unknown_slot);
    LLD_CHECK_EQ(m.credit_cents(), 150);
    LLD_CHECK(m.choose("A2").status == SaleStatus::sold);  // the last juice
    m.insert(Coin::c100);
    m.insert(Coin::c50);
    LLD_CHECK(m.choose("A2").status == SaleStatus::sold_out);
    LLD_CHECK_EQ(m.credit_cents(), 150);
    LLD_CHECK_EQ(motors.releases, 1);
}

// The box holds only 2.00 coins, so 0.60 cannot be paid. Nothing may move:
// the credit, the box, the count, and the motor (never run) are checked.
LLD_TEST(ac_1_5_no_exact_change_refuses_the_sale_and_keeps_the_credit) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, coins({{Coin::c200, 3}}));
    m.insert(Coin::c200);
    const SaleResult r = m.choose("B1");  // 0.60 owed, only 2.00 coins inside
    LLD_CHECK(r.status == SaleStatus::no_change);
    LLD_CHECK_EQ(m.credit_cents(), 200);
    LLD_CHECK(m.coin_box() == coins({{Coin::c200, 3}}));
    LLD_CHECK_EQ(m.slot("B1").count, 3);
    LLD_CHECK_EQ(motors.releases, 0);
}

// The box is empty, so the 0.20 change can only come from the customer's
// own coins. After the sale the box keeps the rest of them: 1.00 + 2 x 0.20.
LLD_TEST(ac_1_6_change_can_use_the_coins_just_inserted) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, Coins{});  // an empty coin box
    m.insert(Coin::c100);
    m.insert(Coin::c20);
    m.insert(Coin::c20);
    LLD_CHECK(m.insert(Coin::c20));
    const SaleResult r = m.choose("B1");  // 1.60 for 1.40
    LLD_CHECK(r.status == SaleStatus::sold);
    LLD_CHECK(r.change == coins({{Coin::c20, 1}}));
    LLD_CHECK(m.coin_box() == coins({{Coin::c100, 1}, {Coin::c20, 2}}));
}
// [/snippet:sale-tests]

// [snippet:jam-tests]
// A1 is set to jam. After the jam the credit, the empty box, and the count
// are unchanged, the slot is marked jammed, a second try is refused without
// running the motor, and cancel gives back the very coin inserted.
LLD_TEST(ac_1_8_a_jam_charges_nothing_and_puts_the_slot_out_of_order) {
    FakeDispenser motors;
    motors.jams.insert("A1");
    VendingMachine m = stocked(motors, Coins{});
    m.insert(Coin::c100);
    LLD_CHECK(m.choose("A1").status == SaleStatus::jammed);
    LLD_CHECK_EQ(m.credit_cents(), 100);
    LLD_CHECK(m.coin_box() == Coins{});
    LLD_CHECK_EQ(m.slot("A1").count, 2);
    LLD_CHECK(m.slot("A1").jammed);

    // The slot is not tried again; nobody else pays for a stuck item.
    LLD_CHECK(m.choose("A1").status == SaleStatus::out_of_order);
    LLD_CHECK_EQ(motors.releases, 1);
    LLD_CHECK(m.cancel() == coins({{Coin::c100, 1}}));
}

// Jam A1, then fix the motor and restock A1 with the door open. The next
// sale from A1 works, and the count is 5 - 1 = 4.
LLD_TEST(ac_3_3_stocking_a_slot_again_clears_the_jam) {
    FakeDispenser motors;
    motors.jams.insert("A1");
    VendingMachine m = stocked(motors, Coins{});
    m.insert(Coin::c100);
    m.choose("A1");  // jams; the result is not needed here
    m.cancel();      // credit must be gone before the door can open
    motors.jams.clear();
    LLD_CHECK(m.open_door());
    m.stock("A1", "Water", 100, 5);
    m.close_door();
    m.insert(Coin::c100);
    LLD_CHECK(m.choose("A1").status == SaleStatus::sold);
    LLD_CHECK_EQ(m.slot("A1").count, 4);
}
// [/snippet:jam-tests]

// [snippet:cancel-tests]
LLD_TEST(ac_2_1_cancel_returns_the_same_coins_not_just_their_value) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, coins({{Coin::c100, 5}}));
    m.insert(Coin::c50);
    m.insert(Coin::c20);
    m.insert(Coin::c20);
    m.insert(Coin::c10);
    LLD_CHECK(m.cancel() == coins({{Coin::c50, 1}, {Coin::c20, 2}, {Coin::c10, 1}}));
    LLD_CHECK_EQ(m.credit_cents(), 0);
    LLD_CHECK(m.coin_box() == coins({{Coin::c100, 5}}));
    LLD_CHECK_EQ(m.display(), std::string("INSERT COINS"));
}

LLD_TEST(ac_2_2_cancel_without_credit_returns_nothing) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, Coins{});
    LLD_CHECK(m.cancel() == Coins{});
    LLD_CHECK(m.choose("A1").status == SaleStatus::no_credit);
    LLD_CHECK_EQ(m.choose("A1").price_cents, 100);
}
// [/snippet:cancel-tests]

// [snippet:door-tests]
LLD_TEST(ac_3_1_the_door_stays_shut_while_a_customer_has_credit) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, Coins{});
    m.insert(Coin::c50);
    LLD_CHECK(!m.open_door());
    LLD_CHECK_EQ(m.credit_cents(), 50);
    LLD_CHECK_THROWS(m.stock("A1", "Water", 100, 1), std::logic_error);
    m.cancel();
    LLD_CHECK(m.open_door());
}

LLD_TEST(ac_3_2_with_the_door_open_coins_are_refused_and_nothing_is_sold) {
    FakeDispenser motors;
    VendingMachine m({"A1"}, motors);  // a new machine starts with the door open
    LLD_CHECK_EQ(m.display(), std::string("SERVICE"));
    LLD_CHECK(!m.insert(Coin::c100));
    LLD_CHECK(m.choose("A1").status == SaleStatus::unavailable);
    LLD_CHECK_EQ(m.credit_cents(), 0);
    LLD_CHECK_EQ(motors.releases, 0);
}

LLD_TEST(ac_3_3_stocking_rejects_bad_prices_counts_and_slots) {
    FakeDispenser motors;
    VendingMachine m({"A1"}, motors);
    LLD_CHECK_THROWS(m.stock("A1", "Water", 0, 1), std::invalid_argument);
    LLD_CHECK_THROWS(m.stock("A1", "Water", 105, 1), std::invalid_argument);
    LLD_CHECK_THROWS(m.stock("A1", "Water", 100, -1), std::invalid_argument);
    LLD_CHECK_THROWS(m.stock("B7", "Water", 100, 1), std::invalid_argument);
    LLD_CHECK_THROWS(VendingMachine({"A1", "A1"}, motors), std::invalid_argument);
}

LLD_TEST(ac_3_4_the_operator_loads_and_takes_coins_only_with_the_door_open) {
    FakeDispenser motors;
    VendingMachine m = stocked(motors, coins({{Coin::c200, 4}}));
    LLD_CHECK_THROWS(m.take_coins(coins({{Coin::c200, 1}})), std::logic_error);
    m.open_door();
    LLD_CHECK_THROWS(m.take_coins(coins({{Coin::c200, 5}})), std::logic_error);
    LLD_CHECK(m.take_coins(coins({{Coin::c200, 3}})) == coins({{Coin::c200, 3}}));
    m.load_coins(coins({{Coin::c10, 10}}));
    LLD_CHECK(m.coin_box() == coins({{Coin::c200, 1}, {Coin::c10, 10}}));
    m.close_door();
    LLD_CHECK_THROWS(m.close_door(), std::logic_error);
}
// [/snippet:door-tests]

// [snippet:invariant-test]
LLD_TEST(inv_1_and_inv_2_every_coin_is_accounted_for) {
    // INV-1: coins inside (box + escrow) = loaded + inserted - returned.
    // INV-2: each sale adds exactly its price to the box.
    // The test keeps its own record of every coin that went in (loaded,
    // inserted) and came out (returned: change and cancels), and after each
    // round compares that record with the coins really inside the machine.
    FakeDispenser motors;
    const Coins loaded = coins({{Coin::c50, 2}, {Coin::c20, 4}, {Coin::c10, 3}});
    VendingMachine m = stocked(motors, loaded);
    // Plenty of stock, so sixty rounds never sell out.
    m.open_door();
    m.stock("A1", "Water", 100, 50);
    m.stock("B1", "Crisps", 140, 50);
    m.close_door();

    Coins inserted;
    Coins returned;
    int sold = 0;
    int jammed = 0;

    const std::vector<Coin> pattern{Coin::c200, Coin::c50, Coin::c20, Coin::c100, Coin::c10};
    for (int round = 0; round < 60; ++round) {
        // The coins repeat in a cycle of five: round 0 gets 2.00, round 1
        // 0.50, ... round 5 2.00 again. `%` is the remainder after division.
        const Coin coin = pattern[static_cast<std::size_t>(round) % pattern.size()];
        m.insert(coin);
        inserted.add(coin);
        // In each cycle of seven rounds, A1 starts jamming at round 3 and
        // the operator clears it at round 5 (3, 10, 17, ... and 5, 12, ...).
        if (round % 7 == 3) motors.jams.insert("A1");
        if (round % 7 == 5) {
            // The operator clears the jam: cancel, open, restock, close.
            motors.jams.clear();
            returned.add(m.cancel());
            m.open_door();
            m.stock("A1", "Water", 100, 50);
            m.close_door();
            m.insert(coin);
            inserted.add(coin);
        }

        const std::int64_t box_before = m.coin_box().total_cents();
        // Even rounds try water from A1, odd rounds crisps from B1.
        const SaleResult r = m.choose(round % 2 == 0 ? "A1" : "B1");
        if (r.status == SaleStatus::jammed) ++jammed;
        if (r.status == SaleStatus::sold) {
            ++sold;
            returned.add(r.change);

            LLD_CHECK_EQ(m.coin_box().total_cents() - box_before, r.price_cents);
        }
        // Every fifth round the customer cancels whatever credit is left
        // (often none, after a sale).
        if (round % 5 == 4) returned.add(m.cancel());

        // INV-1, coin by coin: box plus escrow equals what the record says.
        Coins inside = m.coin_box();
        inside.add(m.escrow());
        Coins expected = loaded;
        expected.add(inserted);
        expected.remove(returned);
        LLD_CHECK(inside == expected);
    }
    // The rounds really sell and really jam (18 and 5 when this was written).
    LLD_CHECK(sold >= 15 && jammed >= 5);
}
// [/snippet:invariant-test]


