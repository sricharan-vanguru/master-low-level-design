// MOD-02 tests: values compare by value and are immutable; the entity keeps
// its identity and invariant while it changes; the service applies the
// schedule.
#include "email_address.hpp"
#include "late_fees.hpp"
#include "member.hpp"
#include "money.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <string>

using namespace lld::kinds;

namespace {
EmailAddress email(const char* text) { return EmailAddress::parse(text).value(); }
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) does the same for
// `actual == expected` and prints both values when they differ;
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type. They come from the site's small test header, lld_test.hpp.
// email("...") is a helper above this snippet: it parses text that is known
// to be valid and returns the EmailAddress (value() would throw if not).
//
// Values: equal amounts are equal, arithmetic makes new values, and the
// original is untouched. static_assert is checked by the compiler, not when
// the test runs: it works because Money's functions are constexpr.
LLD_TEST(money_is_compared_by_value) {
    static_assert(Money::cents(150) == Money::cents(100) + Money::cents(50));
    static_assert(Money::cents(25).times(4) == Money::cents(100));
    static_assert(Money::cents(-1) < Money::cents(0));
    const Money price = Money::cents(300);
    const Money discounted = price - Money::cents(50);  // a new value
    LLD_CHECK(price == Money::cents(300));               // the old one is unchanged
    LLD_CHECK_EQ(discounted.text(), std::string("$2.50"));
    LLD_CHECK_EQ(Money::cents(-50).text(), std::string("-$0.50"));
}

// The rule at its edges: empty text, nothing before '@', nothing after it,
// and two '@'. has_value() is true when parse returned an address.
LLD_TEST(email_addresses_follow_their_rule) {
    LLD_CHECK(EmailAddress::parse("a@b").has_value());
    LLD_CHECK(!EmailAddress::parse("").has_value());
    LLD_CHECK(!EmailAddress::parse("@b").has_value());
    LLD_CHECK(!EmailAddress::parse("a@").has_value());
    LLD_CHECK(!EmailAddress::parse("a@b@c").has_value());
    LLD_CHECK(email("a@b") == email("a@b"));
}

// An entity: its name and address change, its ID does not.
LLD_TEST(member_keeps_identity_while_changing) {
    Member member("M-1", "Ada", email("ada@example.org"));
    member.rename("Ada L.");
    member.change_email(email("ada@new.example"));
    LLD_CHECK_EQ(member.id(), std::string("M-1"));
    LLD_CHECK_EQ(member.name(), std::string("Ada L."));
}

// The invariant holds after every call, including the refused ones: an
// overpayment and a negative payment change nothing, and a negative charge
// throws.
LLD_TEST(member_balance_never_goes_negative) {
    Member member("M-1", "Ada", email("ada@example.org"));
    member.charge(Money::cents(300));
    LLD_CHECK(!member.pay(Money::cents(301)));  // more than owed: refused
    LLD_CHECK(!member.pay(Money::cents(-5)));
    LLD_CHECK(member.balance() == Money::cents(300));
    LLD_CHECK(member.pay(Money::cents(300)));
    LLD_CHECK(member.balance() == Money::cents(0));
    LLD_CHECK_THROWS(member.charge(Money::cents(-1)), std::invalid_argument);
}

// The fee rules at their boundaries, with the default schedule: -3 days is
// free, day 2 is the last free day, day 3 costs 25 cents, and from day 42
// (40 charged days, 40 x 25 = 1'000) the cap applies. Then one real charge.
LLD_TEST(service_applies_grace_rate_and_cap) {
    const LateFeeService fees{FeeSchedule{}};
    LLD_CHECK(fees.fee_for(-3) == Money::cents(0));
    LLD_CHECK(fees.fee_for(2) == Money::cents(0));    // last day of grace
    LLD_CHECK(fees.fee_for(3) == Money::cents(25));   // first charged day
    LLD_CHECK(fees.fee_for(42) == Money::cents(1'000));  // 40 charged days: the cap
    LLD_CHECK(fees.fee_for(43) == Money::cents(1'000));

    Member member("M-1", "Ada", email("ada@example.org"));
    LLD_CHECK(fees.charge_late_return(member, 6) == Money::cents(100));
    LLD_CHECK(member.balance() == Money::cents(100));
}
// [/snippet:tests]
