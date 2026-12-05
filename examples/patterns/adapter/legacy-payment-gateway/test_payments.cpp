#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "before.hpp"
#include "checkout.hpp"
#include "lld_test.hpp"
#include "oldpay.hpp"
#include "oldpay_adapter.hpp"
#include "payments.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test, and LLD_CHECK_EQ(actual, expected)
// records a failure, printing both values, if they are not equal. Both
// come from the site's small test header, lld_test.hpp.
// To test how the checkout reports an expired card, the test must know
// which vendor token the stub turns into the vendor's code 54.
LLD_TEST(before_a_checkout_test_is_written_in_the_vendors_terms) {
    oldpay::Terminal terminal{"test"};
    // tok_expired is the stub's test token for code 54: vendor knowledge.
    const ChargeRequest request{"T-1", "tok_expired", 1000, Currency::eur};
    LLD_CHECK_EQ(before::pay_for_order(request, terminal),
                 std::string{"order T-1: declined (card expired)"});
}
// [/snippet:before-tests]

// [snippet:fake]
// A fake gateway: the test chooses the answer, in the shop's terms. It is
// a second implementation of PaymentGateway, so pay_for_order accepts it
// exactly as it accepts OldPayGateway, and no vendor code is involved.
class FakeGateway final : public PaymentGateway {
public:
    // `answer` is taken by value, then moved into the member: the strings
    // inside are handed over, not copied a second time.
    explicit FakeGateway(ChargeResult answer) : answer_{std::move(answer)} {}
    // The request has no name, because the fake ignores it: whatever is
    // asked, it counts the call and returns a copy of the chosen answer.
    ChargeResult charge(const ChargeRequest&) override {
        ++calls;
        return answer_;
    }
    int calls = 0;  // public, so a test can check how often charge ran

private:
    ChargeResult answer_;
};
// [/snippet:fake]

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for two values that should be equal, and prints both; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's test header,
// lld_test.hpp.

// static_assert is checked by the compiler, not when the tests run: if
// either condition were false, this file would not compile at all.
// is_abstract_v: PaymentGateway has a pure virtual function, so it
// cannot be created on its own.
static_assert(std::is_abstract_v<PaymentGateway>);
static_assert(!std::is_copy_assignable_v<PaymentGateway>);  // protected operator=

// One order shared by the checkout tests. The token "any" means nothing
// to anyone: with a fake gateway, no vendor ever reads it.
const ChargeRequest order{"T-1", "any", 1234, Currency::eur};

// The checkout on its own, with a fake gateway for each of the three
// outcomes. It proves each status becomes the right customer message,
// with no vendor library, token, or code in the test.
LLD_TEST(the_checkout_reports_each_result_in_its_own_words) {
    // The inner braces build the ChargeResult the fake will return:
    // status, reference, reason.
    FakeGateway paid{{ChargeStatus::approved, "R-9", ""}};
    LLD_CHECK_EQ(pay_for_order(order, paid),
                 std::string{"order T-1: paid 12.34 EUR, reference R-9"});
    FakeGateway declined{{ChargeStatus::declined, "", "card expired"}};
    LLD_CHECK_EQ(pay_for_order(order, declined), std::string{"order T-1: declined (card expired)"});
    FakeGateway later{{ChargeStatus::try_again_later, "", "busy"}};
    LLD_CHECK_EQ(pay_for_order(order, later),
                 std::string{"order T-1: not charged yet, will retry (busy)"});
    // pay_for_order called charge exactly once: it does not retry by itself.
    LLD_CHECK_EQ(later.calls, 1);
}

// From here on, the adapter on its own, against the vendor stub. This one
// charges three orders, then reads the stub's log to see exactly what
// the adapter sent: amounts with two decimals (including a leading zero
// for 5 cents) and the right currency numbers. The results of charge are
// not needed, so they are not stored.
LLD_TEST(the_adapter_converts_amounts_and_currencies) {
    oldpay::Terminal terminal{"test"};
    OldPayGateway gateway{terminal};
    gateway.charge({"T-1", "tok_ok", 1234, Currency::eur});
    gateway.charge({"T-2", "tok_ok", 5, Currency::usd});
    gateway.charge({"T-3", "tok_ok", 100000, Currency::gbp});
    LLD_CHECK_EQ(terminal.log.size(), std::size_t{3});
    LLD_CHECK_EQ(terminal.log[0], std::string{"12.34 978"});
    LLD_CHECK_EQ(terminal.log[1], std::string{"0.05 840"});
    LLD_CHECK_EQ(terminal.log[2], std::string{"1000.00 826"});
}

// Calls from_vendor directly with each code the adapter knows, plus one it
// does not (14), and compares the whole ChargeResult with ==. The extra
// brackets around each ChargeResult{...} keep its commas from being read
// as separate arguments to the LLD_CHECK macro.
LLD_TEST(the_adapter_maps_every_vendor_code) {
    // Brings in just this one name, so the checks can say from_vendor.
    using oldpay_conversions::from_vendor;
    LLD_CHECK(from_vendor({0, "OP-1"}) == (ChargeResult{ChargeStatus::approved, "OP-1", ""}));
    LLD_CHECK(from_vendor({51, ""}) ==
              (ChargeResult{ChargeStatus::declined, "", "insufficient funds"}));
    LLD_CHECK(from_vendor({54, ""}) == (ChargeResult{ChargeStatus::declined, "", "card expired"}));
    LLD_CHECK(from_vendor({91, ""}) ==
              (ChargeResult{ChargeStatus::try_again_later, "", "card issuer unavailable"}));
    LLD_CHECK(from_vendor({14, ""}) ==
              (ChargeResult{ChargeStatus::declined, "",
                            "declined by the payment service, code 14"}));
}

// tok_offline makes the stub throw oldpay::LinkDown. The test proves charge
// returns normally instead (if the exception escaped, the test would fail),
// with try_again_later and the vendor's detail kept in the reason.
LLD_TEST(the_vendors_exception_does_not_escape_the_adapter) {
    oldpay::Terminal terminal{"test"};
    OldPayGateway gateway{terminal};
    const ChargeResult result = gateway.charge({"T-1", "tok_offline", 1000, Currency::eur});
    LLD_CHECK(result.status == ChargeStatus::try_again_later);
    LLD_CHECK_EQ(result.reason,
                 std::string{"payment service unreachable: no route to the payment host"});
}

// A zero amount is the shop's mistake: charge throws std::invalid_argument,
// and the empty log proves the vendor was never called.
LLD_TEST(the_adapter_refuses_a_zero_amount_before_calling_the_vendor) {
    oldpay::Terminal terminal{"test"};
    OldPayGateway gateway{terminal};
    LLD_CHECK_THROWS(gateway.charge({"T-1", "tok_ok", 0, Currency::eur}), std::invalid_argument);
    LLD_CHECK(terminal.log.empty());
}

// 10'000'000 cents (the ' only separates digits for reading) is
// "100000.00", one digit more than OldPay's limit of 99999.99. The stub
// answers code 13, "invalid amount", which the adapter does not know, so
// it becomes a decline that keeps the code: an answer, not a lost error.
LLD_TEST(an_amount_too_large_for_the_vendor_is_declined_not_lost) {
    oldpay::Terminal terminal{"test"};
    OldPayGateway gateway{terminal};
    const ChargeResult result = gateway.charge({"T-1", "tok_ok", 10'000'000, Currency::eur});
    LLD_CHECK(result.status == ChargeStatus::declined);
    LLD_CHECK_EQ(result.reason, std::string{"declined by the payment service, code 13"});
}
// [/snippet:tests]
