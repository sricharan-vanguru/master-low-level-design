#include "secret.hpp"
#include "wire.hpp"

#include <lld_test.hpp>

#include <sstream>
#include <type_traits>
#include <utility>

using meters::bytes_of;
using meters::Secret;

// [snippet:secret-tests]
// static_assert(condition) is checked by the compiler, not when the tests
// run: if the condition is false, this file does not compile. The type
// traits from <type_traits> answer questions about Secret at compile time:
// can it be copy-constructed, copy-assigned, and moved without throwing?
static_assert(!std::is_copy_constructible_v<Secret>, "a secret is never copied by accident");
static_assert(!std::is_copy_assignable_v<Secret>);
static_assert(std::is_nothrow_move_constructible_v<Secret>);

// LLD_TEST(name) defines one test, and LLD_CHECK(condition) records a
// failure if the condition is false; both come from lld_test.hpp.
// bytes_of (wire.hpp) turns text into a vector of bytes.
// Proves: equals is true for the same bytes, and false for one different
// byte, for one byte fewer, and for nothing at all.
LLD_TEST(a_secret_matches_only_the_same_bytes) {
    const Secret secret(bytes_of("correct-horse-battery"));
    LLD_CHECK(secret.equals(bytes_of("correct-horse-battery")));
    LLD_CHECK(!secret.equals(bytes_of("correct-horse-batterz")));  // last byte differs
    LLD_CHECK(!secret.equals(bytes_of("correct-horse-batter")));   // one byte shorter
    LLD_CHECK(!secret.equals(bytes_of("")));
}

// Prints a Secret into a string stream, then reads the text back.
// LLD_CHECK_EQ(actual, expected) fails, printing both, unless they are equal.
LLD_TEST(a_secret_never_prints_its_bytes) {
    const Secret secret(bytes_of("correct-horse-battery"));
    std::ostringstream out;
    out << "token=" << secret;
    LLD_CHECK_EQ(out.str(), "token=<secret>");
}
// [/snippet:secret-tests]

LLD_TEST(a_moved_secret_carries_its_bytes_to_the_new_owner) {
    Secret first(bytes_of("correct-horse-battery"));
    Secret second(std::move(first));
    LLD_CHECK(second.equals(bytes_of("correct-horse-battery")));
    Secret third(bytes_of("another-secret-value"));
    third = std::move(second);
    LLD_CHECK(third.equals(bytes_of("correct-horse-battery")));
}
