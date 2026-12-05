// Each fix is a refactoring, so each pair must agree wherever the flawed
// version was right. Where the flawed version was wrong, the test says so.
#include "feature_envy.hpp"
#include "flag_argument.hpp"
#include "lld_test.hpp"
#include "message_chain.hpp"
#include "primitive_obsession.hpp"
#include "shotgun_surgery.hpp"
#include "temporal_coupling.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

LLD_TEST(primitive_obsession_typed_fee_agrees_with_the_old_one) {
    using namespace primitive_obsession;
    int differences = 0;
    for (const std::int64_t metres : {0, 1'999, 2'000, 2'001, 3'000, 3'001, 7'250}) {
        for (const int minutes : {0, 14, 15, 60}) {
            for (const int priority : {0, 1}) {
                for (const std::int64_t basket : {0, 2'999, 3'000}) {
                    const double old_fee = flawed::delivery_fee(
                        static_cast<double>(metres) / 1'000, minutes, priority,
                        static_cast<double>(basket) / 100);
                    const fixed::Cents new_fee = fixed::delivery_fee(
                        fixed::Metres{metres}, std::chrono::minutes{minutes},
                        priority == 1 ? fixed::Priority::high : fixed::Priority::normal,
                        fixed::Cents{basket});
                    if (std::llround(old_fee * 100) != new_fee.value) {
                        ++differences;
                    }
                }
            }
        }
    }
    LLD_CHECK_EQ(differences, 0);
}

// [snippet:drift]
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure, printing both values, if they are not equal. Both come
// from the site's small test header, lld_test.hpp.
//
// Sets up one member's order whose total, 10.05, is not a multiple of ten
// cents, and proves two things: the two flawed copies disagree by a cent,
// and after the fix both screens give the receipt's answer.
LLD_TEST(feature_envy_copies_drift_apart) {
    using feature_envy::Item;
    // Each inner {...} is one Item: name, price in cents, quantity.
    // 670 + 335 is 1'005 cents.
    const std::vector<Item> items{{"noodles", 670, 1}, {"dumplings", 335, 1}};  // 10.05
    // The flawed Order is a plain struct, so braces fill its members in
    // order: a copy of items, then member = true.
    const feature_envy::flawed::Order old_order{items, true};
    // The two envious copies round the member discount differently.
    // Receipt: 1'005 - 1'005 / 10 is 1'005 - 100, so 905.
    // Checkout: 1'005 * 9 / 10 is 9'045 / 10, so 904.
    LLD_CHECK_EQ(feature_envy::flawed::receipt_total(old_order), 905);
    LLD_CHECK_EQ(feature_envy::flawed::checkout_total(old_order), 904);

    // The fixed Order calls its constructor, which copies the items (they
    // are const here, so they cannot be moved from). Both screens now
    // return order.total_cents(), so they must agree.
    const feature_envy::fixed::Order order{items, true};
    LLD_CHECK_EQ(feature_envy::fixed::receipt_total(order), 905);
    LLD_CHECK_EQ(feature_envy::fixed::checkout_total(order), 905);
}
// [/snippet:drift]

LLD_TEST(feature_envy_moved_total_agrees_with_the_receipt) {
    using feature_envy::Item;
    const std::vector<std::vector<Item>> baskets{
        {}, {{"tea", 250, 2}}, {{"noodles", 670, 1}, {"dumplings", 335, 3}}, {{"pizza", 1'299, 4}}};
    for (const std::vector<Item>& basket : baskets) {
        for (const bool member : {false, true}) {
            LLD_CHECK_EQ(feature_envy::fixed::Order(basket, member).total_cents(),
                         feature_envy::flawed::receipt_total({basket, member}));
        }
    }
}

LLD_TEST(shotgun_surgery_rules_in_one_place_agree_with_the_four_functions) {
    using namespace shotgun_surgery;
    for (const Payment payment : {Payment::card, Payment::cash, Payment::voucher}) {
        const fixed::PaymentRules rules = fixed::rules_for(payment);
        LLD_CHECK_EQ(std::string(rules.label), std::string(flawed::label(payment)));
        LLD_CHECK_EQ(rules.surcharge_cents, flawed::surcharge_cents(payment));
        LLD_CHECK_EQ(rules.refundable, flawed::refundable(payment));
        LLD_CHECK_EQ(rules.courier_collects_money, flawed::courier_collects_money(payment));
    }
}

LLD_TEST(flag_arguments_named_give_the_same_text) {
    using namespace flag_argument;
    for (const bool late : {false, true}) {
        for (const bool sms : {false, true}) {
            LLD_CHECK_EQ(fixed::notification_text("Ana", late ? fixed::Progress::late : fixed::Progress::on_time,
                                                   sms ? fixed::Channel::sms : fixed::Channel::email),
                         flawed::notification_text("Ana", late, sms));
        }
    }
}

LLD_TEST(message_chain_question_gives_the_same_answer) {
    using namespace message_chain;
    for (const std::int64_t balance : {0, 999, 1'000, 1'001}) {
        const flawed::Customer old_customer{flawed::Account{flawed::Wallet{balance}}};
        const fixed::Customer customer{fixed::Account{fixed::Wallet{balance}}};
        LLD_CHECK_EQ(fixed::can_place_order(customer, 1'000),
                     flawed::can_place_order(old_customer, 1'000));
    }
}

// [snippet:temporal]
// LLD_CHECK_THROWS(expression, type) fails the test unless the expression
// throws an exception of that type.
//
// Proves two things. First, the flawed courier throws if it is asked
// before it has a vehicle: the wrong order is caught only at run time.
// Second, once both couriers have a scooter (range 12'000 m), they give
// the same answer at 0, exactly at the range, and one metre past it.
LLD_TEST(temporal_coupling_the_old_courier_fails_if_used_too_soon) {
    using namespace temporal_coupling;
    flawed::Courier old_courier("Sam");
    LLD_CHECK_THROWS(old_courier.can_take(1'000), std::logic_error);
    // The step the new screen forgot. From here on, can_take works.
    old_courier.set_vehicle(Vehicle::scooter);

    // The fixed courier gets its vehicle in the constructor: no second step
    // to forget.
    const fixed::Courier courier("Sam", Vehicle::scooter);
    for (const int metres : {0, 12'000, 12'001}) {
        LLD_CHECK_EQ(courier.can_take(metres), old_courier.can_take(metres));
    }
}
// [/snippet:temporal]
