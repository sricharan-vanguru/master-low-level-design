// Step 2: the step 1 tests, in a group whose base currency is EUR, and
// the change: expenses in other currencies at fixed rates. Tests are named
// after the acceptance criteria on the CS-09 page.

#include <array>
#include <cstdint>
#include <optional>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "group.hpp"
#include "lld_test.hpp"

using namespace expenses;

namespace expenses {
std::ostream& operator<<(std::ostream& out, Money money) { return out << to_string(money); }
std::ostream& operator<<(std::ostream& out, const std::optional<Money>& money) {
    return out << (money ? to_string(*money) : "no value");
}
std::ostream& operator<<(std::ostream& out, Reason reason) { return out << to_string(reason); }
std::ostream& operator<<(std::ostream& out, const std::optional<Reason>& reason) {
    return out << (reason ? to_string(*reason) : "accepted");
}
std::ostream& operator<<(std::ostream& out, const Shares& shares) {
    for (const Share& share : shares) out << share.member << '=' << to_string(share.amount) << ' ';
    return out;
}
std::ostream& operator<<(std::ostream& out, const std::vector<Transfer>& plan) {
    for (const Transfer& t : plan) out << t.from << "->" << t.to << ' ' << to_string(t.amount) << "; ";
    return out;
}
}  // namespace expenses

namespace {

const std::vector<MemberId> four = {"Asha", "Ben", "Chen", "Dana"};

// The rates every test uses: 1 USD = 0.92 EUR, 1 GBP = 1.17 EUR.
RateTable euros() { return RateTable("EUR", {{"USD", 920'000}, {"GBP", 1'170'000}}); }

// An expense that must be accepted, with an empty one if it was not.
Accepted accepted_of(Group& group, const Expense& expense) {
    const SplitResult result = group.add_expense(expense);
    LLD_CHECK(std::holds_alternative<Accepted>(result));
    if (const auto* accepted = std::get_if<Accepted>(&result)) return *accepted;
    return {};
}

// The shares of an expense that must be accepted.
Shares shares_of(Group& group, const Expense& expense) { return accepted_of(group, expense).shares; }

// The reason an expense that must be refused was refused, and a check that
// the refusal left every balance as it was.
std::optional<Reason> refusal_of(Group& group, const Expense& expense) {
    const Balances before = group.balances();
    const SplitResult result = group.add_expense(expense);
    LLD_CHECK(group.balances() == before);
    if (const auto* rejection = std::get_if<Rejection>(&result)) {
        LLD_CHECK(!rejection->detail.empty());
        return rejection->reason;
    }
    return std::nullopt;
}

}  // namespace

// [snippet:split-tests]
LLD_TEST(ac_1_1_a_group_starts_with_every_member_at_zero) {
    const Group group(four, euros());
    LLD_CHECK_EQ(group.balances().size(), std::size_t{4});
    for (const auto& [member, balance] : group.balances()) LLD_CHECK_EQ(balance, Money{});
}

LLD_TEST(ac_1_2_a_group_set_up_wrong_is_refused) {
    LLD_CHECK_THROWS(Group({}, euros()), std::invalid_argument);
    LLD_CHECK_THROWS(Group({"Asha", ""}, euros()), std::invalid_argument);
    LLD_CHECK_THROWS(Group({"Asha", "Ben", "Asha"}, euros()), std::invalid_argument);
}

LLD_TEST(ac_2_1_an_equal_split_that_divides_evenly) {
    Group group(four, euros());
    const Shares shares = shares_of(group, {"Dinner", "Asha", units(100), "EUR", Equal{four}});
    LLD_CHECK_EQ(shares, (Shares{{"Asha", units(25)}, {"Ben", units(25)}, {"Chen", units(25)},
                                 {"Dana", units(25)}}));
    LLD_CHECK_EQ(group.balances().at("Asha"), units(75));
    LLD_CHECK_EQ(group.balances().at("Ben"), units(-25));
}

LLD_TEST(ac_2_2_left_over_cents_go_to_the_first_members_listed) {
    Group group(four, euros());
    // 1000 / 3 = 333 rest 1; 1001 / 3 = 333 rest 2.
    LLD_CHECK_EQ(shares_of(group, {"Taxi", "Ben", cents(1000), "EUR", Equal{{"Chen", "Asha", "Ben"}}}),
                 (Shares{{"Chen", cents(334)}, {"Asha", cents(333)}, {"Ben", cents(333)}}));
    LLD_CHECK_EQ(shares_of(group, {"Taxi", "Ben", cents(1001), "EUR", Equal{{"Chen", "Asha", "Ben"}}}),
                 (Shares{{"Chen", cents(334)}, {"Asha", cents(334)}, {"Ben", cents(333)}}));
}

LLD_TEST(ac_2_3_the_same_expense_always_splits_the_same_way) {
    Group a(four, euros());
    Group b(four, euros());
    const Expense taxi{"Taxi", "Ben", cents(1001), "EUR", Equal{{"Dana", "Ben", "Chen"}}};
    LLD_CHECK_EQ(shares_of(a, taxi), shares_of(b, taxi));
    LLD_CHECK(a.balances() == b.balances());
}

LLD_TEST(ac_2_4_one_cent_among_many_goes_to_the_first) {
    Group group(four, euros());
    LLD_CHECK_EQ(shares_of(group, {"Sweet", "Asha", cents(1), "EUR", Equal{four}}),
                 (Shares{{"Asha", cents(1)}, {"Ben", cents(0)}, {"Chen", cents(0)}, {"Dana", cents(0)}}));
}

LLD_TEST(ac_3_1_exact_parts_are_owed_as_typed) {
    Group group(four, euros());
    const Shares parts{{"Asha", cents(10001)}, {"Ben", cents(0)}, {"Dana", cents(19999)}};
    LLD_CHECK_EQ(shares_of(group, {"Hotel", "Chen", units(300), "EUR",
                                   Exact{{{"Asha", cents(10001)}, {"Ben", cents(0)}, {"Dana", cents(19999)}}}}),
                 parts);
    LLD_CHECK_EQ(group.balances().at("Chen"), units(300));
}

LLD_TEST(ac_3_2_exact_parts_must_add_up_to_the_amount) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", units(100)}, {"Ben", units(199)}}}}),
                 std::optional{Reason::exact_sum_mismatch});
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", units(100)}, {"Ben", units(201)}}}}),
                 std::optional{Reason::exact_sum_mismatch});
    // The amount is reached by the first part, and a later one is extra.
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", units(300)}, {"Ben", cents(1)}}}}),
                 std::optional{Reason::exact_sum_mismatch});
    // A part so big that adding it would overflow is still just "too much".
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", units(100)}, {"Ben", cents(INT64_MAX)}}}}),
                 std::optional{Reason::exact_sum_mismatch});
}

LLD_TEST(ac_3_3_a_negative_exact_part_is_refused) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", units(310)}, {"Ben", units(-10)}}}}),
                 std::optional{Reason::negative_part});
    // One cent below zero is refused too, even with the sum made to fit.
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "EUR",
                                    Exact{{{"Asha", cents(30001)}, {"Ben", cents(-1)}}}}),
                 std::optional{Reason::negative_part});
}

LLD_TEST(ac_4_1_a_percent_split_that_divides_evenly) {
    Group group(four, euros());
    LLD_CHECK_EQ(shares_of(group, {"Car", "Dana", units(200), "EUR",
                                   Percent{{{"Asha", 50}, {"Ben", 30}, {"Dana", 20}}}}),
                 (Shares{{"Asha", units(100)}, {"Ben", units(60)}, {"Dana", units(40)}}));
}

LLD_TEST(ac_4_2_percents_must_add_up_to_100) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Car", "Dana", units(200), "EUR", Percent{{{"Asha", 50}, {"Ben", 49}}}}),
                 std::optional{Reason::percent_sum_mismatch});
    LLD_CHECK_EQ(refusal_of(group, {"Car", "Dana", units(200), "EUR", Percent{{{"Asha", 50}, {"Ben", 51}}}}),
                 std::optional{Reason::percent_sum_mismatch});
    LLD_CHECK_EQ(refusal_of(group, {"Car", "Dana", units(200), "EUR", Percent{{{"Asha", 100}, {"Ben", 1}}}}),
                 std::optional{Reason::percent_sum_mismatch});
    LLD_CHECK_EQ(refusal_of(group, {"Car", "Dana", units(200), "EUR",
                                    Percent{{{"Asha", 110}, {"Ben", -10}}}}),
                 std::optional{Reason::negative_part});
    LLD_CHECK_EQ(refusal_of(group, {"Car", "Dana", units(200), "EUR", Percent{{{"Asha", 101}, {"Ben", -1}}}}),
                 std::optional{Reason::negative_part});
}

LLD_TEST(ac_4_3_a_spare_cent_goes_to_whoever_rounding_cost_most) {
    Group group(four, euros());
    // 75% of 3 cents is 2.25 and 25% is 0.75. Rounding down costs Ben
    // 0.75, so Ben gets the spare cent, not Asha who is listed first.
    LLD_CHECK_EQ(shares_of(group, {"Gum", "Dana", cents(3), "EUR", Percent{{{"Asha", 75}, {"Ben", 25}}}}),
                 (Shares{{"Asha", cents(2)}, {"Ben", cents(1)}}));
    // 45.67 at 50/25/25: 22.835, 11.4175, 11.4175. Ben and Dana lose more
    // (0.75 of a cent) than Asha (0.5), and they tie: both get a cent.
    LLD_CHECK_EQ(shares_of(group, {"Food", "Dana", cents(4567), "EUR",
                                   Percent{{{"Asha", 50}, {"Ben", 25}, {"Dana", 25}}}}),
                 (Shares{{"Asha", cents(2283)}, {"Ben", cents(1142)}, {"Dana", cents(1142)}}));
}

LLD_TEST(ac_4_4_equal_losses_give_the_cent_to_the_one_listed_first) {
    Group group(four, euros());
    // 1 cent at 50/50: both lose half a cent; the first listed pays it.
    LLD_CHECK_EQ(shares_of(group, {"Gum", "Asha", cents(1), "EUR", Percent{{{"Ben", 50}, {"Asha", 50}}}}),
                 (Shares{{"Ben", cents(1)}, {"Asha", cents(0)}}));
}

LLD_TEST(ac_4_5_a_zero_percent_member_never_gets_a_cent) {
    Group group(four, euros());
    LLD_CHECK_EQ(shares_of(group, {"Gum", "Asha", cents(2), "EUR",
                                   Percent{{{"Ben", 0}, {"Asha", 50}, {"Chen", 50}}}}),
                 (Shares{{"Ben", cents(0)}, {"Asha", cents(1)}, {"Chen", cents(1)}}));
    LLD_CHECK_EQ(shares_of(group, {"Gum", "Asha", cents(1), "EUR", Percent{{{"Ben", 0}, {"Asha", 100}}}}),
                 (Shares{{"Ben", cents(0)}, {"Asha", cents(1)}}));
}
// [/snippet:split-tests]

// [snippet:validation-tests]
LLD_TEST(ac_5_1_the_amount_must_be_positive_and_not_too_large) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Free", "Asha", cents(0), "EUR", Equal{four}}),
                 std::optional{Reason::amount_not_positive});
    LLD_CHECK_EQ(refusal_of(group, {"Refund", "Asha", cents(-500), "EUR", Equal{four}}),
                 std::optional{Reason::amount_not_positive});
    LLD_CHECK_EQ(refusal_of(group, {"Yacht", "Asha", max_amount + cents(1), "EUR", Equal{four}}),
                 std::optional{Reason::amount_too_large});
    // The largest amount is accepted, with exact parts as big as it is.
    const Shares big = shares_of(group, {"House", "Asha", max_amount, "EUR",
                                         Exact{{{"Ben", max_amount}, {"Chen", Money{}}}}});
    LLD_CHECK_EQ(big.at(0).amount, max_amount);
}

LLD_TEST(ac_5_2_everyone_named_must_be_in_the_group) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Eve", units(60), "EUR", Equal{four}}),
                 std::optional{Reason::unknown_member});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR", Equal{{"Asha", "Eve"}}}),
                 std::optional{Reason::unknown_member});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR", Exact{{{"Eve", units(60)}}}}),
                 std::optional{Reason::unknown_member});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR", Percent{{{"Eve", 100}}}}),
                 std::optional{Reason::unknown_member});
}

LLD_TEST(ac_5_3_a_split_must_name_someone_and_nobody_twice) {
    Group group(four, euros());
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR",
                                    Equal{}}), std::optional{Reason::empty_split});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR",
                                    Exact{}}), std::optional{Reason::empty_split});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR",
                                    Percent{}}), std::optional{Reason::empty_split});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR", Equal{{"Ben", "Chen", "Ben"}}}),
                 std::optional{Reason::duplicate_member});
    LLD_CHECK_EQ(refusal_of(group, {"Boat", "Asha", units(60), "EUR", Percent{{{"Ben", 50}, {"Ben", 50}}}}),
                 std::optional{Reason::duplicate_member});
}

LLD_TEST(ac_5_4_the_payer_need_not_share_the_expense) {
    Group group(four, euros());
    static_cast<void>(shares_of(group, {"Gift", "Asha", units(30), "EUR", Equal{{"Ben", "Chen", "Dana"}}}));
    LLD_CHECK_EQ(group.balances().at("Asha"), units(30));
    LLD_CHECK_EQ(group.balances().at("Dana"), units(-10));
}
// [/snippet:validation-tests]

// [snippet:invariant-test]
// The key invariant, against many random expenses, some of them invalid:
// every split's shares add up to its amount converted once to EUR, and
// the balances add up to exactly zero after every expense and transfer,
// accepted or refused. The seed is fixed, so a failure happens again on
// the next run.
LLD_TEST(ac_6_1_balances_always_add_up_to_zero) {
    const std::vector<MemberId> people = {"Asha", "Ben", "Chen", "Dana", "Eli", "Fay", "Gus"};
    Group group(people, euros());
    std::mt19937 random(2026);
    auto pick = [&random](std::int64_t low, std::int64_t high) {
        return std::uniform_int_distribution<std::int64_t>(low, high)(random);
    };
    int accepted = 0;
    for (int round = 0; round < 3000; ++round) {
        // Pick a payer (sometimes a stranger) and some of the members.
        const MemberId payer = pick(0, 20) == 0 ? "Zed" : people[static_cast<std::size_t>(pick(0, 6))];
        std::vector<MemberId> among;
        for (const MemberId& person : people) {
            if (pick(0, 1) == 1) among.push_back(person);
        }
        const Money amount = cents(pick(-2, 100'000));
        // Three currencies with a rate, and CHF, which has none.
        const std::array<Currency, 4> codes = {"EUR", "USD", "GBP", "CHF"};
        const Currency currency = codes[static_cast<std::size_t>(pick(0, 3))];
        Split split = Equal{among};
        if (round % 3 == 1) {  // exact parts: random, then the last fixed up (mostly)
            Exact exact;
            Money left = amount;
            for (const MemberId& person : among) {
                const Money part = cents(pick(0, left.cents > 0 ? left.cents : 0));
                exact.parts.emplace_back(person, part);
                left -= part;
            }
            if (!exact.parts.empty() && pick(0, 9) != 0) exact.parts.back().second += left;
            split = exact;
        } else if (round % 3 == 2) {  // percents: the same idea out of 100
            Percent percent;
            int left = 100;
            for (const MemberId& person : among) {
                const int share = static_cast<int>(pick(0, left));
                percent.parts.emplace_back(person, share);
                left -= share;
            }
            if (!percent.parts.empty() && pick(0, 9) != 0) percent.parts.back().second += left;
            split = percent;
        }
        const SplitResult result = group.add_expense({"random", payer, amount, currency, split});
        if (const auto* expense = std::get_if<Accepted>(&result)) {
            ++accepted;
            // The base amount is the total converted once, and the shares
            // add up to exactly it.
            LLD_CHECK_EQ(std::optional{expense->base_amount}, euros().to_base(amount, currency));
            Money sum;
            for (const Share& share : expense->shares) sum += share.amount;
            LLD_CHECK_EQ(sum, expense->base_amount);
        }
        LLD_CHECK_EQ(sum_of(group.balances()), Money{});

        if (round % 10 == 0) {  // now and then, someone pays someone back
            static_cast<void>(group.record_transfer({people[static_cast<std::size_t>(pick(0, 6))],
                                                     people[static_cast<std::size_t>(pick(0, 6))],
                                                     cents(pick(-1, 5'000))}));
            LLD_CHECK_EQ(sum_of(group.balances()), Money{});
        }
    }
    // Most rounds must be accepted, or the test proves little.
    LLD_CHECK(accepted > 1500);  // a quarter use CHF, which has no rate
}
// [/snippet:invariant-test]

LLD_TEST(ac_6_2_allocate_gives_out_exactly_the_total) {
    std::mt19937 random(7);
    for (int round = 0; round < 2000; ++round) {
        std::vector<std::int64_t> weights(std::uniform_int_distribution<std::size_t>(1, 9)(random));
        for (std::int64_t& weight : weights) weight = std::uniform_int_distribution<std::int64_t>(0, 1000)(random);
        weights.front() += 1;  // the weights must not all be zero
        const Money total = cents(std::uniform_int_distribution<std::int64_t>(0, 1'000'000)(random));
        std::int64_t weight_sum = 0;
        for (const std::int64_t weight : weights) weight_sum += weight;

        Money sum;
        const std::vector<Money> parts = allocate(total, weights);
        for (std::size_t i = 0; i < parts.size(); ++i) {
            sum += parts[i];
            // Each part is its exact share rounded down, or one cent more.
            const std::int64_t floor = total.cents * weights[i] / weight_sum;
            LLD_CHECK(parts[i].cents == floor || parts[i].cents == floor + 1);
        }
        LLD_CHECK_EQ(sum, total);
    }
    LLD_CHECK_THROWS(allocate(units(1), {0, 0}), std::invalid_argument);
    LLD_CHECK_THROWS(allocate(units(1), {}), std::invalid_argument);
}

// [snippet:settle-tests]
LLD_TEST(ac_7_1_recording_the_suggested_transfers_settles_everyone) {
    Group group(four, euros());
    static_cast<void>(shares_of(group, {"Dinner", "Asha", cents(10001), "EUR", Equal{four}}));
    static_cast<void>(shares_of(group, {"Hotel", "Ben", units(300), "EUR",
                                        Percent{{{"Chen", 70}, {"Dana", 30}}}}));
    static_cast<void>(shares_of(group, {"Taxi", "Dana", cents(999), "EUR", Equal{{"Asha", "Chen"}}}));
    const std::vector<Transfer> plan = settle_up(group.balances());
    LLD_CHECK(plan.size() <= 3);  // at most one fewer than the members
    for (const Transfer& transfer : plan) {
        LLD_CHECK(transfer.amount > Money{});
        LLD_CHECK(!group.record_transfer(transfer).has_value());
    }
    for (const auto& [member, balance] : group.balances()) LLD_CHECK_EQ(balance, Money{});
}

LLD_TEST(ac_7_2_the_biggest_debtor_pays_the_biggest_creditor_first) {
    const Balances balances{{"Asha", units(50)}, {"Ben", units(-80)}, {"Chen", units(30)}, {"Dana", units(0)}};
    LLD_CHECK_EQ(settle_up(balances),
                 (std::vector<Transfer>{{"Ben", "Asha", units(50)}, {"Ben", "Chen", units(30)}}));
    // A tie goes to the name that sorts first, so the plan is repeatable.
    const Balances tie{{"Asha", units(10)}, {"Ben", units(10)}, {"Chen", units(-10)}, {"Dana", units(-10)}};
    LLD_CHECK_EQ(settle_up(tie),
                 (std::vector<Transfer>{{"Chen", "Asha", units(10)}, {"Dana", "Ben", units(10)}}));
}

LLD_TEST(ac_7_3_greedy_is_not_always_the_fewest_transfers) {
    // {Asha +6, Chen -3, Dana -3} and {Ben +5, Eli -5} each add up to zero,
    // so three transfers can settle them. Greedy first pays Asha from Eli,
    // the biggest debtor, mixing the two sets, and needs four.
    const Balances balances{{"Asha", units(6)}, {"Ben", units(5)}, {"Chen", units(-3)},
                            {"Dana", units(-3)}, {"Eli", units(-5)}};
    const std::vector<Transfer> plan = settle_up(balances);
    LLD_CHECK_EQ(plan.size(), std::size_t{4});

    // A three-transfer plan exists, and really does settle everyone.
    Group group({"Asha", "Ben", "Chen", "Dana", "Eli"}, euros());
    static_cast<void>(shares_of(group, {"a", "Asha", units(6), "EUR",
                                        Exact{{{"Chen", units(3)}, {"Dana", units(3)}}}}));
    static_cast<void>(shares_of(group, {"b", "Ben", units(5), "EUR", Exact{{{"Eli", units(5)}}}}));
    LLD_CHECK(group.balances() == balances);
    for (const Transfer& transfer : std::vector<Transfer>{
             {"Chen", "Asha", units(3)}, {"Dana", "Asha", units(3)}, {"Eli", "Ben", units(5)}}) {
        LLD_CHECK(!group.record_transfer(transfer).has_value());
    }
    for (const auto& [member, balance] : group.balances()) LLD_CHECK_EQ(balance, Money{});
}

LLD_TEST(ac_7_4_nothing_to_settle_and_bad_balances) {
    LLD_CHECK(settle_up(Group(four, euros()).balances()).empty());
    LLD_CHECK_THROWS(settle_up({{"Asha", units(1)}, {"Ben", units(0)}}), std::invalid_argument);
}

LLD_TEST(ac_7_5_a_bad_transfer_is_refused_and_changes_nothing) {
    Group group(four, euros());
    const Balances before = group.balances();
    auto reason = [&group](const Transfer& transfer) {
        const std::optional<Rejection> rejection = group.record_transfer(transfer);
        return rejection ? std::optional{rejection->reason} : std::nullopt;
    };
    LLD_CHECK_EQ(reason({"Eve", "Ben", units(5)}), std::optional{Reason::unknown_member});
    LLD_CHECK_EQ(reason({"Ben", "Eve", units(5)}), std::optional{Reason::unknown_member});
    LLD_CHECK_EQ(reason({"Ben", "Ben", units(5)}), std::optional{Reason::same_member});
    LLD_CHECK_EQ(reason({"Ben", "Asha", units(0)}), std::optional{Reason::amount_not_positive});
    LLD_CHECK_EQ(reason({"Ben", "Asha", max_amount + cents(1)}), std::optional{Reason::amount_too_large});
    LLD_CHECK(group.balances() == before);
    LLD_CHECK_EQ(reason({"Ben", "Asha", units(5)}), std::optional<Reason>{});
    LLD_CHECK_EQ(group.balances().at("Ben"), units(5));
    LLD_CHECK_EQ(group.balances().at("Asha"), units(-5));
}
// [/snippet:settle-tests]

// [snippet:currency-tests]
LLD_TEST(ac_8_1_a_base_currency_expense_is_not_converted) {
    Group group(four, euros());
    const Accepted dinner = accepted_of(group, {"Dinner", "Asha", cents(10001), "EUR", Equal{four}});
    LLD_CHECK_EQ(dinner.base_amount, cents(10001));
    LLD_CHECK_EQ(dinner.shares, (Shares{{"Asha", cents(2501)}, {"Ben", cents(2500)}, {"Chen", cents(2500)},
                                        {"Dana", cents(2500)}}));
}

LLD_TEST(ac_8_2_a_foreign_expense_is_converted_at_the_fixed_rate) {
    Group group(four, euros());
    LLD_CHECK_EQ(accepted_of(group, {"Taxi", "Ben", units(10), "USD", Equal{{"Ben", "Chen"}}}).base_amount,
                 cents(920));
    LLD_CHECK_EQ(group.balances().at("Ben"), cents(460));  // paid 9.20 EUR, owes 4.60 of it
    LLD_CHECK_EQ(group.balances().at("Chen"), cents(-460));
    LLD_CHECK_EQ(accepted_of(group, {"Hotel", "Chen", units(300), "GBP", Equal{four}}).base_amount, units(351));
    LLD_CHECK_EQ(group.base_currency(), Currency("EUR"));
}

LLD_TEST(ac_8_3_conversion_rounds_to_the_nearest_cent_a_half_up) {
    const RateTable rates("EUR", {{"HLF", 500'000}, {"LOW", 499'999}, {"USD", 920'000},
                                  {"A", 1'004'999}, {"B", 1'005'000}});
    LLD_CHECK_EQ(rates.to_base(cents(1), "HLF"), std::optional{cents(1)});  // 0.5 cent: up
    LLD_CHECK_EQ(rates.to_base(cents(3), "HLF"), std::optional{cents(2)});  // 1.5: up
    LLD_CHECK_EQ(rates.to_base(cents(1), "LOW"), std::optional{cents(0)});  // 0.499999: down
    LLD_CHECK_EQ(rates.to_base(units(1), "A"), std::optional{units(1)});     // 100.4999: down
    LLD_CHECK_EQ(rates.to_base(units(1), "B"), std::optional{cents(101)});   // 100.5: up
    LLD_CHECK_EQ(rates.to_base(cents(4567), "USD"), std::optional{cents(4202)});  // 4201.64: up
    LLD_CHECK_EQ(rates.to_base(cents(4567), "EUR"), std::optional{cents(4567)});  // the base: as is
    LLD_CHECK_EQ(rates.to_base(cents(0), "USD"), std::optional{cents(0)});
}

LLD_TEST(ac_8_4_the_total_is_converted_once_then_split) {
    Group group(four, euros());
    const Accepted stamps = accepted_of(group, {"Stamps", "Asha", units(1), "USD", Equal{{"Ben", "Chen", "Dana"}}});
    LLD_CHECK_EQ(stamps.base_amount, cents(92));
    LLD_CHECK_EQ(stamps.shares, (Shares{{"Ben", cents(31)}, {"Chen", cents(31)}, {"Dana", cents(30)}}));
    LLD_CHECK_EQ(group.balances().at("Asha"), cents(92));
    LLD_CHECK_EQ(sum_of(group.balances()), Money{});

    // Why not convert each share? Split in USD first (34, 33, 33 cents)
    // and convert each one, and the shares come to 91 cents, not 92: the
    // payer would be owed a cent that nobody owes.
    Money converted_apart;
    for (const Money share : allocate(units(1), {1, 1, 1})) converted_apart += *euros().to_base(share, "USD");
    LLD_CHECK_EQ(converted_apart, cents(91));
}

LLD_TEST(ac_8_5_exact_parts_are_checked_in_the_expense_currency) {
    Group group(four, euros());
    // 300.00 GBP is 351.00 EUR; the parts are in GBP and split it by weight.
    LLD_CHECK_EQ(shares_of(group, {"Hotel", "Chen", units(300), "GBP",
                                   Exact{{{"Asha", units(100)}, {"Ben", units(100)}, {"Chen", units(50)},
                                          {"Dana", units(50)}}}}),
                 (Shares{{"Asha", units(117)}, {"Ben", units(117)}, {"Chen", cents(5850)}, {"Dana", cents(5850)}}));
    // Parts that add up to the EUR value, not the GBP amount, are refused.
    LLD_CHECK_EQ(refusal_of(group, {"Hotel", "Chen", units(300), "GBP",
                                    Exact{{{"Asha", units(200)}, {"Ben", units(151)}}}}),
                 std::optional{Reason::exact_sum_mismatch});
    // 0.10 USD is 9.2 cents, rounded to 9. The parts (5 and 5 cents) make
    // 4.5 each: both lose half a cent, so the first listed gets the spare.
    LLD_CHECK_EQ(shares_of(group, {"Gum", "Ben", cents(10), "USD", Exact{{{"Chen", cents(5)}, {"Ben", cents(5)}}}}),
                 (Shares{{"Chen", cents(5)}, {"Ben", cents(4)}}));
    // Uneven parts keep their proportion: 1.00 USD as 0.25 + 0.75 is 0.92
    // EUR as 0.23 + 0.69.
    LLD_CHECK_EQ(shares_of(group, {"Pens", "Ben", units(1), "USD", Exact{{{"Chen", cents(25)}, {"Dana", cents(75)}}}}),
                 (Shares{{"Chen", cents(23)}, {"Dana", cents(69)}}));
    LLD_CHECK_EQ(sum_of(group.balances()), Money{});
}

LLD_TEST(ac_8_6_an_unknown_currency_is_refused_with_a_reason) {
    Group group(four, euros());
    for (const Currency& code : {Currency("CHF"), Currency(""), Currency("usd"), Currency("EUR ")}) {
        LLD_CHECK_EQ(refusal_of(group, {"Fondue", "Ben", units(80), code, Equal{four}}),
                     std::optional{Reason::unknown_currency});
    }
    const SplitResult result = group.add_expense({"Fondue", "Ben", units(80), "CHF", Equal{four}});
    const auto* rejection = std::get_if<Rejection>(&result);
    LLD_CHECK(rejection != nullptr && rejection->detail.find("CHF") != std::string::npos);
    LLD_CHECK_EQ(euros().to_base(units(1), "CHF"), std::optional<Money>{});
}

LLD_TEST(ac_8_7_an_amount_that_converts_to_zero_is_refused) {
    // One millionth of a euro per unit: 1 cent is worth 0.000001 cent.
    Group group(four, RateTable("EUR", {{"TNY", 1}}));
    LLD_CHECK_EQ(refusal_of(group, {"Crumb", "Ben", cents(1), "TNY", Equal{four}}),
                 std::optional{Reason::rounds_to_zero});
    // 5,000 cents of it is worth 0.005 cent, still zero. 500,000 cents is
    // worth half a cent, which rounds up to one.
    LLD_CHECK_EQ(refusal_of(group, {"Crumb", "Ben", cents(5'000), "TNY", Equal{four}}),
                 std::optional{Reason::rounds_to_zero});
    LLD_CHECK_EQ(accepted_of(group, {"Crumb", "Ben", cents(500'000), "TNY", Equal{four}}).base_amount, cents(1));
}

LLD_TEST(ac_8_8_an_amount_that_converts_to_over_the_cap_is_refused) {
    Group group(four, RateTable("EUR", {{"DBL", 2'000'000}}));
    LLD_CHECK_EQ(refusal_of(group, {"Villa", "Ben", cents(max_amount.cents / 2 + 1), "DBL", Equal{four}}),
                 std::optional{Reason::amount_too_large});
    LLD_CHECK_EQ(accepted_of(group, {"Villa", "Ben", cents(max_amount.cents / 2), "DBL", Equal{four}}).base_amount,
                 max_amount);
    // The cap on the amount itself is still checked in its own currency.
    LLD_CHECK_EQ(refusal_of(group, {"Villa", "Ben", max_amount + cents(1), "EUR", Equal{four}}),
                 std::optional{Reason::amount_too_large});
}

LLD_TEST(ac_8_9_a_rate_table_set_up_wrong_is_refused) {
    LLD_CHECK_THROWS(RateTable("", {}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"", 1'000'000}}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"USD", 0}}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"USD", -920'000}}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"USD", RateTable::max_rate + 1}}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"EUR", 999'999}}), std::invalid_argument);
    LLD_CHECK_THROWS(RateTable("EUR", {{"EUR", 1'000'001}}), std::invalid_argument);
    // The edges that are allowed: the base at exactly one, and max_rate.
    const RateTable edges("EUR", {{"EUR", RateTable::one}, {"MAX", RateTable::max_rate}});
    LLD_CHECK_EQ(edges.to_base(cents(1), "EUR"), std::optional{cents(1)});
    LLD_CHECK_EQ(edges.to_base(max_amount, "MAX"), std::optional{cents(max_amount.cents * 1'000)});
    LLD_CHECK_EQ(RateTable("EUR", {}).to_base(cents(7), "EUR"), std::optional{cents(7)});
}
// [/snippet:currency-tests]
