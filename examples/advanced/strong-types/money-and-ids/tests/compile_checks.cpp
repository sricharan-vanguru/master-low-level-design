// Checks that misuse does not compile. Each static_assert is checked when
// this file is compiled; the test function exists so that ctest runs it.
#include "invoice.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <string>
#include <type_traits>

using pay::Currency;
using pay::CustomerId;
using pay::InvoiceId;
using pay::Money;

// [snippet:compile-checks]
// A concept is a named yes-or-no question about types, answered by the
// compiler. `requires(A a, B b) { a + b; }` means "given an A named a and
// a B named b, would the expression a + b compile?". Nothing is run; the
// compiler only checks the expression. So addable<Money, Money> is true,
// and addable<Money, std::int64_t> is false.
template <typename A, typename B>
concept addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
concept multipliable = requires(A a, B b) { a * b; };

// True if Money::from_minor accepts a T. A call that would pick a deleted
// function counts as not compiling, so makes_money<double> is false.
template <typename T>
concept makes_money = requires(T units) { Money::from_minor(units, Currency::eur); };

// static_assert(condition) stops the build with an error if the condition
// is false. The std::is_..._v traits from <type_traits> answer questions
// such as "can a CustomerId be made from these arguments?" at compile time.

// Ids: no silent conversion from a number, and no mixing of kinds.
// is_convertible asks about implicit conversion only (what `explicit`
// forbids); is_constructible asks whether any constructor accepts the
// arguments, explicit or not.
static_assert(!std::is_convertible_v<std::uint64_t, CustomerId>);
static_assert(!std::is_constructible_v<InvoiceId, CustomerId>);
static_assert(!std::is_default_constructible_v<CustomerId>);
static_assert(!addable<CustomerId, CustomerId>);
static_assert(sizeof(CustomerId) == sizeof(std::uint64_t));  // no space cost
static_assert(std::is_trivially_copyable_v<CustomerId>);

// The swapped call from the old API no longer compiles.
static_assert(std::is_constructible_v<pay::Invoice, InvoiceId, CustomerId, Currency>);
static_assert(!std::is_constructible_v<pay::Invoice, CustomerId, InvoiceId, Currency>);

// Money: only the operations that mean something.
static_assert(addable<Money, Money>);
static_assert(!addable<Money, std::int64_t>);
static_assert(multipliable<Money, std::int64_t>);
static_assert(multipliable<int, Money>);
static_assert(!multipliable<Money, Money>);
static_assert(!multipliable<Money, double>);
static_assert(makes_money<std::int64_t>);
static_assert(makes_money<int>);
static_assert(!makes_money<double>);
// Money's constructor is private, so from outside the class it does not
// count: only from_minor can make a Money.
static_assert(!std::is_constructible_v<Money, std::int64_t, Currency>);  // only via from_minor

// Rules checked at run time still need their types: no Quantity from text.
static_assert(!std::is_convertible_v<int, pay::Quantity>);
static_assert(!std::is_constructible_v<pay::Quantity, std::string>);
// [/snippet:compile-checks]

LLD_TEST(misuse_does_not_compile) { LLD_CHECK(true); }
