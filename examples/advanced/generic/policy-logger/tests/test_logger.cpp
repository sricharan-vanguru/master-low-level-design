#include "level.hpp"
#include "logger.hpp"
#include "policies.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

using namespace logging;

// [snippet:concept-checks]
// The concepts are tested like any other code: the policies must satisfy
// them, and things that are not policies must not.
// static_assert(condition) is checked while compiling: if the condition is
// false, the build stops with an error. So these checks need no test run.
// LogFormat<PlainFormat> asks the concept's question about PlainFormat
// and gives true or false.
static_assert(LogFormat<PlainFormat> && LogFormat<JsonFormat>);
static_assert(LogSink<MemorySink> && LogSink<StreamSink> && LogSink<CallbackSink>);
static_assert(LockingPolicy<SingleThreaded> && LockingPolicy<MutexLocked>);

// The negative checks: ! turns "does not satisfy" into a true assertion.
static_assert(!LogSink<int>);
static_assert(!LogFormat<MemorySink>);   // has no format
static_assert(!LogSink<PlainFormat>);    // has no write
static_assert(!LockingPolicy<std::mutex>);  // no Guard, though it can be made with no arguments

// A Logger with a wrong argument cannot even be named.
// MakesLogger<F, S> is true if Logger<F, S> is a valid type. Inside this
// requires-expression, a Logger whose arguments break its concepts makes
// the answer false instead of stopping the build, because F and S are
// this concept's own parameters.
template <typename F, typename S>
concept MakesLogger = requires { typename Logger<F, S>; };
static_assert(MakesLogger<PlainFormat, MemorySink>);
static_assert(!MakesLogger<PlainFormat, int>);  // int is not a LogSink
static_assert(!MakesLogger<MemorySink, PlainFormat>);  // arguments swapped

// The logger finds flush only if it exists, so a renamed or private flush
// would silently stop being called. This check makes that a failed build.
// It asks directly about StreamSink, not through a template parameter, so
// if sink.flush() stopped compiling, this line would be a compile error.
static_assert(requires(StreamSink& sink) { sink.flush(); });
// [/snippet:concept-checks]

// [snippet:format-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, printing both values, if they are not equal. Both come from
// the site's small test header, lld_test.hpp.

// A format is tested on its own: no logger, no sink, just text in and out.
LLD_TEST(plain_format_puts_the_level_in_brackets) {
    std::string out;
    // PlainFormat{} makes a temporary format object just for this call.
    PlainFormat{}.format(Level::warning, "disk 91% full", out);
    LLD_CHECK_EQ(out, std::string("[warning] disk 91% full"));
}

// The message holds four kinds of character that JSON needs escaped. In the C++
// literal below, \" is a double quote, \\ one backslash, \n a newline, and
// \x01 the control character with code 1. The expected line is a raw
// string, taken as written, and shows each one escaped:
//   double quote  ->  \"        newline  ->  \n
//   backslash     ->  \\        code 1   ->  \u0001
LLD_TEST(json_format_escapes_what_would_break_the_line) {
    std::string out;
    JsonFormat{}.format(Level::error, "say \"hi\"\\\n\x01", out);
    LLD_CHECK_EQ(out, std::string(R"({"level":"error","message":"say \"hi\"\\\n\u0001"})"));
}
// [/snippet:format-tests]

// [snippet:level-tests]
// LLD_CHECK(condition) records a failure if the condition is false. It is
// used for the vectors below because LLD_CHECK_EQ prints both values, and
// a std::vector cannot be printed with <<.

// Minimum warning: one call at each level, and only the top two are kept.
LLD_TEST(levels_below_the_minimum_are_dropped) {
    Logger<PlainFormat, MemorySink, SingleThreaded, Level::warning> log(MemorySink{});
    log.debug("a");
    log.info("b");
    log.warning("c");
    log.error("d");
    const std::vector<std::string> expected{"[warning] c", "[error] d"};
    // == on two vectors: same length, and equal element by element.
    LLD_CHECK(log.sink().lines() == expected);
}

// Minimum info. The lambda `make` counts its own calls in `built`, which
// it captures by reference ([&]). A debug call must not run it; an info
// call must run it exactly once and keep one line.
LLD_TEST(a_dropped_level_does_not_build_its_message) {
    Logger<PlainFormat, MemorySink, SingleThreaded, Level::info> log(MemorySink{});
    int built = 0;
    auto make = [&] {
        ++built;
        return std::string("details");
    };
    log.log_with<Level::debug>(make);
    LLD_CHECK_EQ(built, 0);
    log.log_with<Level::info>(make);
    LLD_CHECK_EQ(built, 1);
    // std::size_t{1} is the number 1 in the unsigned type that size()
    // returns, so both sides of the comparison have the same type.
    LLD_CHECK_EQ(log.sink().lines().size(), std::size_t{1});
}
// [/snippet:level-tests]

LLD_TEST(flush_reaches_a_sink_that_has_flush) {
    std::ostringstream out;
    Logger<PlainFormat, StreamSink> log(StreamSink{out});
    log.info("one");
    log.flush();
    LLD_CHECK_EQ(out.str(), std::string("[info] one\n"));
}

LLD_TEST(flush_is_allowed_on_a_sink_without_flush) {
    Logger<PlainFormat, MemorySink> log(MemorySink{});
    log.info("one");
    log.flush();  // MemorySink has no flush: this compiles and does nothing
    LLD_CHECK_EQ(log.sink().lines().size(), std::size_t{1});
}

LLD_TEST(a_callback_sink_receives_each_line) {
    std::vector<std::string> seen;
    Logger<JsonFormat, CallbackSink> log(
        CallbackSink{[&](std::string_view line) { seen.emplace_back(line); }});
    log.info("x");
    LLD_CHECK_EQ(seen.size(), std::size_t{1});
    LLD_CHECK_EQ(seen[0], std::string(R"({"level":"info","message":"x"})"));
}

// [snippet:threads-test]
// Four threads share one logger. With MutexLocked, every line arrives
// whole and none is lost. ThreadSanitizer checks this test for data races;
// with SingleThreaded instead, it reports them.
LLD_TEST(a_mutex_locked_logger_can_be_shared_between_threads) {
    Logger<PlainFormat, MemorySink, MutexLocked> log(MemorySink{});
    // This inner block exists to end the threads: a std::jthread joins
    // (waits for its thread to finish) in its destructor, and the vector
    // destroys all four at the closing brace.
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t) {
            // emplace_back starts a thread running this lambda. [&log, t]
            // shares the one logger by reference, and copies t, so each
            // thread keeps its own number even after the loop moves on.
            // Each thread logs 250 lines: 4 x 250 = 1000 in all.
            threads.emplace_back([&log, t] {
                for (int i = 0; i < 250; ++i) log.info("thread " + std::to_string(t));
            });
        }
    }  // the jthreads join here
    // Every thread has finished, so reading the sink without the lock is
    // safe. `lines` is a reference to the vector inside the sink, not a copy.
    const std::vector<std::string>& lines = log.sink().lines();
    LLD_CHECK_EQ(lines.size(), std::size_t{1000});  // none lost
    // A whole line is "[info] thread N" with one digit N: 6 + 1 + 6 + 1 + 1
    // = 15 characters. Count the lines with exactly that shape.
    std::size_t whole = 0;
    for (const std::string& line : lines) {
        if (line.size() == 15 && line.starts_with("[info] thread ")) ++whole;
    }
    LLD_CHECK_EQ(whole, std::size_t{1000});
}
// [/snippet:threads-test]

// [snippet:size-test]
// [[no_unique_address]] lets empty policies take no space, so a logger is
// the size of its sink. GCC and Clang do this on Linux; MSVC ignores the
// standard attribute and needs [[msvc::no_unique_address]].
// StreamSink holds one pointer; PlainFormat and SingleThreaded hold
// nothing. So the whole logger should be exactly one pointer in size.
LLD_TEST(empty_policies_take_no_space) {
    LLD_CHECK_EQ(sizeof(Logger<PlainFormat, StreamSink>), sizeof(StreamSink));
}
// [/snippet:size-test]
