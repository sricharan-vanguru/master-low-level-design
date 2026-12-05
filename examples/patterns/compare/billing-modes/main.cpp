// One billing problem, three kinds of variation: the plan's formula (as a
// Template Method and as a Strategy), and the account's stage (as State).

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "billing.hpp"
#include "state_form.hpp"
#include "strategy_form.hpp"
#include "template_form.hpp"

namespace {

using billing::money;

void compare_plan_forms() {
    const template_form::FlatBill flat_bill;
    const template_form::MeteredBill metered_bill;
    const template_form::TieredBill tiered_bill;
    const template_form::MonthlyBill* bills[] = {&flat_bill, &metered_bill, &tiered_bill};

    const strategy_form::Flat flat;
    const strategy_form::Metered metered;
    const strategy_form::Tiered tiered;
    const strategy_form::PricingRule* rules[] = {&flat, &metered, &tiered};

    std::cout << "template:";
    for (const auto* bill : bills) {
        std::cout << ' ' << bill->plan() << ' ' << money(bill->total(120));
    }
    std::cout << "\nstrategy:";
    for (const auto* rule : rules) {
        std::cout << ' ' << rule->name() << ' ' << money(strategy_form::bill_total(*rule, 120));
    }
    std::cout << "\nmetered at 1200 GB is capped: " << money(metered_bill.total(1200)) << '\n';
}

void change_plan() {
    strategy_form::Account account{std::make_unique<strategy_form::Metered>()};
    std::cout << "strategy: " << account.plan() << ' ' << money(account.close_month(120));
    account.change_plan(std::make_unique<strategy_form::Flat>());
    std::cout << ", then the customer picks " << account.plan() << ' '
              << money(account.close_month(120)) << '\n';
}

void lifecycle() {
    state_form::Account account{std::make_unique<strategy_form::Metered>(), 2};
    int month = 0;
    const auto close = [&](int gigabytes) {
        const std::string before = account.describe();
        const billing::Cents due = account.close_month(gigabytes);
        std::cout << "  month " << ++month << ", " << before << ": " << money(due) << " -> "
                  << account.status() << '\n';
    };

    std::cout << "state, 80 GB a month on " << account.plan() << ":\n";
    close(80);
    close(80);
    close(80);
    account.payment_failed();
    std::cout << "  payment failed -> " << account.status() << '\n';
    close(80);
    account.payment_received();
    std::cout << "  payment received -> " << account.status() << '\n';
    account.change_plan(std::make_unique<strategy_form::Flat>());
    std::cout << "  the customer picks " << account.plan() << '\n';
    close(80);

    state_form::Account fresh{std::make_unique<strategy_form::Flat>(), 1};
    try {
        fresh.payment_failed();
    } catch (const std::logic_error& error) {
        std::cout << "refused: " << error.what() << '\n';
    }
}

}  // namespace

int main() {
    compare_plan_forms();
    change_plan();
    lifecycle();
}
