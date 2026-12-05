#include <memory>
#include <stdexcept>
#include <string>

#include "billing.hpp"
#include "lld_test.hpp"
#include "state_form.hpp"
#include "strategy_form.hpp"
#include "template_form.hpp"

// [snippet:tests]
LLD_TEST(tax_rounds_to_the_nearest_cent_and_refuses_negative_amounts) {
    LLD_CHECK_EQ(billing::with_tax(0), billing::Cents{0});
    LLD_CHECK_EQ(billing::with_tax(1), billing::Cents{1});  // 1.2 cents
    LLD_CHECK_EQ(billing::with_tax(3), billing::Cents{4});  // 3.6 cents
    LLD_CHECK_EQ(billing::with_tax(1'000), billing::Cents{1'200});
    LLD_CHECK_THROWS(billing::with_tax(-1), std::invalid_argument);
    LLD_CHECK_EQ(billing::money(1'205), std::string{"12.05"});
}

LLD_TEST(the_template_and_strategy_forms_agree_on_every_plan) {
    const template_form::FlatBill flat_bill;
    const template_form::MeteredBill metered_bill;
    const template_form::TieredBill tiered_bill;
    const strategy_form::Flat flat;
    const strategy_form::Metered metered;
    const strategy_form::Tiered tiered;
    for (const int gigabytes : {0, 1, 50, 51, 120, 1'200}) {
        LLD_CHECK_EQ(flat_bill.total(gigabytes), strategy_form::bill_total(flat, gigabytes));
        LLD_CHECK_EQ(metered_bill.total(gigabytes), strategy_form::bill_total(metered, gigabytes));
        LLD_CHECK_EQ(tiered_bill.total(gigabytes), strategy_form::bill_total(tiered, gigabytes));
    }
    LLD_CHECK_EQ(tiered_bill.total(50), billing::Cents{0});
    LLD_CHECK_EQ(metered_bill.total(1'200), billing::Cents{6'000});  // capped at 50.00, then tax
    LLD_CHECK_THROWS(metered_bill.total(-1), std::invalid_argument);
    LLD_CHECK_THROWS(strategy_form::bill_total(metered, -1), std::invalid_argument);
}

LLD_TEST(a_changed_plan_applies_to_the_next_bill) {
    strategy_form::Account account{std::make_unique<strategy_form::Metered>()};
    LLD_CHECK_EQ(account.close_month(120), billing::Cents{720});
    account.change_plan(std::make_unique<strategy_form::Flat>());
    LLD_CHECK_EQ(account.close_month(120), billing::Cents{1'200});
    LLD_CHECK_THROWS(account.change_plan(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(account.plan(), std::string_view{"flat"});  // unchanged by the refusal
    LLD_CHECK_THROWS(strategy_form::Account{nullptr}, std::invalid_argument);
}

LLD_TEST(a_trial_counts_down_and_ends_by_itself) {
    state_form::Account account{std::make_unique<strategy_form::Flat>(), 2};
    LLD_CHECK_EQ(account.describe(), std::string{"trial (2 free months left)"});
    LLD_CHECK_EQ(account.close_month(80), billing::Cents{0});
    LLD_CHECK_EQ(account.describe(), std::string{"trial (1 free month left)"});
    LLD_CHECK_EQ(account.close_month(80), billing::Cents{0});
    LLD_CHECK_EQ(account.status(), std::string_view{"active"});
    LLD_CHECK_EQ(account.close_month(80), billing::Cents{1'200});

    const state_form::Account no_trial{std::make_unique<strategy_form::Flat>(), 0};
    LLD_CHECK_EQ(no_trial.status(), std::string_view{"active"});
    LLD_CHECK_THROWS((state_form::Account{std::make_unique<strategy_form::Flat>(), -1}),
                     std::invalid_argument);
}

LLD_TEST(an_overdue_account_pays_a_late_fee_until_it_pays) {
    state_form::Account account{std::make_unique<strategy_form::Metered>(), 0};
    account.payment_failed();
    LLD_CHECK_EQ(account.status(), std::string_view{"overdue"});
    LLD_CHECK_EQ(account.close_month(80), billing::Cents{480 + 500});
    account.payment_failed();  // still overdue
    LLD_CHECK_EQ(account.status(), std::string_view{"overdue"});
    account.payment_received();
    LLD_CHECK_EQ(account.status(), std::string_view{"active"});
    LLD_CHECK_EQ(account.close_month(80), billing::Cents{480});
}

LLD_TEST(payments_are_refused_during_a_trial_and_change_nothing) {
    state_form::Account account{std::make_unique<strategy_form::Flat>(), 1};
    LLD_CHECK_THROWS(account.payment_failed(), std::logic_error);
    LLD_CHECK_THROWS(account.payment_received(), std::logic_error);
    LLD_CHECK_EQ(account.describe(), std::string{"trial (1 free month left)"});
}

LLD_TEST(the_plan_and_the_stage_vary_independently) {
    state_form::Account account{std::make_unique<strategy_form::Flat>(), 1};
    account.change_plan(std::make_unique<strategy_form::Tiered>());  // during the trial
    LLD_CHECK_EQ(account.close_month(120), billing::Cents{0});       // still free
    LLD_CHECK_EQ(account.close_month(120), billing::Cents{672});     // tiered, now active
    LLD_CHECK_THROWS(account.change_plan(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(account.plan(), std::string_view{"tiered"});
}
// [/snippet:tests]
