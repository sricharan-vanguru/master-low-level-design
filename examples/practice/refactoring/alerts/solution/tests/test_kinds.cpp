// PRC-08 task 4: tests the refactoring made possible. Each kind is checked on
// its own, without going through a variant, and the type system now rules out
// alerts with fields from another kind.
#include "alerts.hpp"
#include "lld_test.hpp"

#include <string>
#include <variant>

using namespace prc_refactor_alerts;

static_assert(AlertKind<LowBalance> && AlertKind<LargePayment> && AlertKind<NewDevice>);

// A kind that forgets a rule does not satisfy the concept, so it could not be
// visited by describe, priority, or channel.
struct Unfinished {
    std::string describe() const { return "?"; }
};
static_assert(!AlertKind<Unfinished>);

LLD_TEST(each_kind_on_its_own) {
    const LowBalance low{"acc-1", -1, 5000};
    LLD_CHECK_EQ(low.priority(), 3);
    LLD_CHECK(low.usual_channel() == Channel::email);
    const LargePayment payment{"acc-2", 99999, "x"};
    LLD_CHECK_EQ(payment.priority(), 1);
    LLD_CHECK(payment.usual_channel() == Channel::push);
}

LLD_TEST(an_alert_holds_exactly_one_kind) {
    const Alert alert = large_payment_alert("acc-2", 5000, "Garage Ltd");
    LLD_CHECK(std::holds_alternative<LargePayment>(alert));
    LLD_CHECK_EQ(std::get<LargePayment>(alert).payee, std::string("Garage Ltd"));
    LLD_CHECK(std::get_if<LowBalance>(&alert) == nullptr);  // no balance to read by mistake
}
