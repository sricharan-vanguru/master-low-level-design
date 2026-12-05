#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "before.hpp"
#include "codec.hpp"
#include "decorators.hpp"
#include "lld_test.hpp"
#include "sink.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, and prints both values, unless actual == expected. They come
// from the site's small test header, lld_test.hpp.
//
// The test writes "aaab" twice: once with no steps, which must store it
// unchanged, and once with both steps, which must read back as "aaab"
// after undoing the steps in reverse.
LLD_TEST(before_every_combination_goes_through_one_class) {
    std::string plain;
    // A temporary writer: created, used for one write, and destroyed at
    // the end of the statement. `{}` gives the default Options: no steps.
    before::RecordWriter{plain, {}}.write("aaab");
    LLD_CHECK_EQ(plain, std::string{"aaab"});

    std::string both;
    before::RecordWriter{both, {.compress = true, .key = "k"}}.write("aaab");
    LLD_CHECK_EQ(rle_decode(xor_with(both, "k")), std::string{"aaab"});
}
// There is no way to ask for "encrypt, then compress", or to add a
// step, without changing RecordWriter.
// [/snippet:before-tests]

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for actual == expected and prints both values; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the test header lld_test.hpp.
//
// static_assert checks a claim while the program compiles, so these two
// cannot fail at run time: the build would stop first. Sink is abstract
// (no plain Sink can be created), and a decorator cannot be copied.
static_assert(std::is_abstract_v<Sink>);
static_assert(!std::is_copy_constructible_v<RleSink>);

// Each decorator on its own, wrapped round a MemorySink so that the
// test can read exactly what it passed on.
LLD_TEST(each_decorator_changes_or_watches_the_bytes) {
    std::string out;
    RleSink rle{std::make_unique<MemorySink>(out)};
    rle.write("aaab");
    // Three a's, then one b. The literal is split into pieces because
    // "\x03a" would be read as the single hex byte 0x3a; the compiler
    // joins neighbouring literals into one string.
    const std::string expected{"\x03" "a" "\x01" "b"};
    LLD_CHECK_EQ(out, expected);

    // XorSink changes the bytes, and xor_with with the same key gets the
    // original back.
    std::string mixed;
    XorSink xor_sink{std::make_unique<MemorySink>(mixed), "k3y"};
    xor_sink.write("hello");
    LLD_CHECK(mixed != "hello");
    LLD_CHECK_EQ(xor_with(mixed, "k3y"), std::string{"hello"});

    // CountingSink passes the bytes on unchanged and counts all 5.
    std::string same;
    CountingSink counting{std::make_unique<MemorySink>(same)};
    counting.write("hello");
    LLD_CHECK_EQ(same, std::string{"hello"});
    LLD_CHECK_EQ(counting.count(), std::size_t{5});
}

// Two chains of the same two decorators, in opposite orders. Each one
// must read back to the record when its steps are undone in reverse.
LLD_TEST(the_decorators_combine_in_either_order) {
    const std::string record = "aaaaaaaabbbbbbbbcccccccc";
    std::string first;
    RleSink compress_then_encrypt{std::make_unique<XorSink>(std::make_unique<MemorySink>(first), "k3y")};
    compress_then_encrypt.write(record);
    LLD_CHECK_EQ(rle_decode(xor_with(first, "k3y")), record);

    std::string second;
    XorSink encrypt_then_compress{std::make_unique<RleSink>(std::make_unique<MemorySink>(second)), "k3y"};
    encrypt_then_compress.write(record);
    LLD_CHECK_EQ(xor_with(rle_decode(second), "k3y"), record);
}

// The same two chains, checked by size: compressing first stores 3 runs
// as 6 bytes; XORing first leaves no two equal bytes side by side, so all
// 24 bytes become runs of 1, stored as 48 bytes.
LLD_TEST(the_order_changes_the_result) {
    const std::string record = "aaaaaaaabbbbbbbbcccccccc";
    std::string first;
    RleSink compress_then_encrypt{std::make_unique<XorSink>(std::make_unique<MemorySink>(first), "k3y")};
    compress_then_encrypt.write(record);
    std::string second;
    XorSink encrypt_then_compress{std::make_unique<RleSink>(std::make_unique<MemorySink>(second)), "k3y"};
    encrypt_then_compress.write(record);
    LLD_CHECK_EQ(first.size(), std::size_t{6});
    LLD_CHECK_EQ(second.size(), std::size_t{48});  // XOR broke up every run
}

// A count must fit in one byte, so a run of 300 is stored as 255 + 45:
// 0xff is 255 and 0x2d is 45. Reading back gives all 300 again.
LLD_TEST(long_runs_are_split_at_255) {
    std::string out;
    RleSink rle{std::make_unique<MemorySink>(out)};
    // std::string(300, 'x') is 300 copies of 'x'. Round brackets matter
    // here: with braces, std::string would treat 300 and 'x' as a list of
    // two characters, and since 300 does not fit in a char, the line would
    // not even compile.
    rle.write(std::string(300, 'x'));
    const std::string expected{"\xff" "x" "\x2d" "x"};
    LLD_CHECK_EQ(out, expected);
    LLD_CHECK_EQ(rle_decode(out), std::string(300, 'x'));
}

// "ab" uses key bytes k and 3; the second write must carry on with y and
// k, not start again at k. So two writes match one write of "abcd".
LLD_TEST(the_key_keeps_its_place_across_writes) {
    std::string out;
    XorSink xor_sink{std::make_unique<MemorySink>(out), "k3y"};
    xor_sink.write("ab");
    xor_sink.write("cd");
    LLD_CHECK_EQ(out, xor_with("abcd", "k3y"));
}

// CountingSink is put INSIDE an RleSink. The test keeps a reference to it
// before handing it over, and reads the count through that reference.
LLD_TEST(a_wrapped_decorator_stays_reachable_through_an_observer) {
    std::string out;
    auto counting = std::make_unique<CountingSink>(std::make_unique<MemorySink>(out));
    const CountingSink& counter = *counting;  // taken while the type is still known
    // `chain` now owns the CountingSink; `counting` is empty, but the
    // object did not move, so `counter` is still valid.
    RleSink chain{std::move(counting)};
    // RleSink turns "aaaa" into 2 bytes (04 'a') before CountingSink sees it.
    chain.write("aaaa");
    LLD_CHECK_EQ(counter.count(), std::size_t{2});  // it counts what reaches it
}

// The two constructor checks: a null next sink (nullptr becomes an empty
// std::unique_ptr), and an empty key.
LLD_TEST(a_decorator_needs_a_sink_and_a_key) {
    LLD_CHECK_THROWS(RleSink{nullptr}, std::invalid_argument);
    std::string out;
    LLD_CHECK_THROWS(XorSink(std::make_unique<MemorySink>(out), ""), std::invalid_argument);
}

// rle_decode refuses data RleSink could never have written: a count with
// no byte after it (odd length), and a run of length 0.
LLD_TEST(bad_run_length_data_is_refused) {
    LLD_CHECK_THROWS(rle_decode("\x02"), std::invalid_argument);
    // The 2 gives the length. Without it, the string would stop at the
    // first '\0' byte and be empty.
    const std::string zero_run{"\x00" "a", 2};
    LLD_CHECK_THROWS(rle_decode(zero_run), std::invalid_argument);
}
// [/snippet:tests]
