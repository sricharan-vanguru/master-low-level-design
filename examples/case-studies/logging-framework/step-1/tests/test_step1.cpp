// Step 1: loggers, levels, sinks, formats, the async sink, and failures.
// Tests are named after the acceptance criteria on the CS-04 page.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "async_sink.hpp"
#include "format.hpp"
#include "lld_test.hpp"
#include "log_system.hpp"
#include "sinks.hpp"

using namespace logging;
using namespace std::chrono;

namespace {

// [snippet:fixtures]
// Helpers shared by the tests below. Each test gets its own fresh objects,
// so no test can be affected by another.

// One fixed moment, 2026-03-01 09:00:00.000 UTC, used as "now" everywhere.
const Timestamp t0 = sys_days{2026y / March / 1} + 9h;

// A clock that always says t0, so every time a test checks is known.
Clock fixed_clock() {
    return [] { return t0; };
}

// A record from the logger "test" at time t0, for tests that call a sink
// directly instead of going through a logger.
Record make(Level level, std::string message) {
    return Record{level, "test", std::move(message), t0};
}

// One memory sink at a given minimum level, in a log system of its own.
// A test makes a Rig, logs through rig.logs, and reads what arrived in
// rig.captured.
struct Rig {
    // Members are destroyed in the reverse of their order here, so logs
    // (and its sink, which refers to captured) goes first.
    Captured captured;  // declared first, so it outlives the system
    LogSystem logs;

    explicit Rig(Level sink_min = Level::debug, Level default_level = Level::info)
        : logs(routes(captured, sink_min), fixed_clock(), default_level) {}

    // The one route: a MemorySink adding to `into`, at level `min`.
    static std::vector<Route> routes(Captured& into, Level min) {
        std::vector<Route> r;
        r.push_back({std::make_unique<MemorySink>(into), min});
        return r;
    }
};

// A sink whose write waits until the test opens it. With it the test
// decides when the async sink's worker is busy, so a full queue is not a
// matter of timing.
class GateSink final : public Sink {
public:
    explicit GateSink(Captured& into) : into_(into) {}

    // Counts that a write has started (and tells wait_until_entered), then
    // blocks until open() has been called. Once the gate is open it stays
    // open, so later writes pass straight through.
    void write(const Record& record) override {
        std::unique_lock lock(mutex_);
        ++entered_;
        changed_.notify_all();
        changed_.wait(lock, [&] { return open_; });
        lock.unlock();
        into_.add(record);
    }
    void flush() override {}

    // Notify under the lock: once the worker sees open_ it can return and
    // the sink can be destroyed, so the gate must not touch changed_ after
    // releasing the mutex (a test destroys the sink while opening it).
    void open() {
        const std::lock_guard lock(mutex_);
        open_ = true;
        changed_.notify_all();
    }
    // Blocks the test until write has been entered at least n times, so
    // the test knows the worker really is stuck inside a write.
    void wait_until_entered(int n) {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return entered_ >= n; });
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    int entered_ = 0;
    bool open_ = false;
    Captured& into_;
};
// [/snippet:fixtures]

class ThrowingSink final : public Sink {
public:
    void write(const Record&) override { throw std::runtime_error("disk full"); }
    void flush() override { throw std::runtime_error("disk full"); }
};

std::filesystem::path scratch_file(const std::string& stem) {
    std::random_device random;
    return std::filesystem::temp_directory_path() /
           (stem + "_" + std::to_string(random()) + ".log");
}

std::vector<std::string> read_lines(const std::filesystem::path& path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    return lines;
}

}  // namespace

// [snippet:level-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) does the
// same for "equal", printing both values when they differ. A failed check
// does not stop the test; the rest of it still runs. They come from the
// site's small test header, lld_test.hpp.

// Sets up a logger at info and logs once at each level. Proves that only
// records at or above the logger's level reach the sink, in order.
LLD_TEST(ac_1_1_a_logger_passes_records_at_or_above_its_level) {
    Rig rig;  // loggers start at info
    Logger& log = rig.logs.logger("payments");
    log.debug("not kept");
    log.info("kept 1");
    log.warn("kept 2");
    log.error("kept 3");
    // The extra brackets around the vector stop the macro from reading
    // the commas inside the braces as separators between its arguments.
    LLD_CHECK(rig.captured.messages() == (std::vector<std::string>{"kept 1", "kept 2", "kept 3"}));
}

// Asks for "http" twice. Proves both calls return the very same object
// (same address, `&a == &b`), and that another name gives another logger.
LLD_TEST(ac_1_2_the_same_name_gives_the_same_logger) {
    Rig rig;
    Logger& a = rig.logs.logger("http");
    Logger& b = rig.logs.logger("http");
    LLD_CHECK(&a == &b);
    LLD_CHECK(&a != &rig.logs.logger("payments"));
    LLD_CHECK(a.name() == "http");
}

// Loggers start at warn here. Proves that set_level on one logger takes
// effect for its next record, and leaves other loggers alone.
LLD_TEST(ac_1_3_a_level_can_change_while_the_program_runs) {
    Rig rig(Level::debug, Level::warn);  // sink takes everything; loggers start at warn
    Logger& log = rig.logs.logger("http");
    LLD_CHECK(log.level() == Level::warn);
    log.info("before");  // below warn: not kept
    log.set_level(Level::debug);
    log.debug("after");
    LLD_CHECK(rig.logs.logger("payments").level() == Level::warn);  // only http changed
    LLD_CHECK(rig.captured.messages() == std::vector<std::string>{"after"});
}
// [/snippet:level-tests]

// [snippet:route-tests]
LLD_TEST(ac_2_1_each_sink_gets_records_at_or_above_its_own_minimum) {
    Captured everything;
    Captured problems;
    std::vector<Route> routes;
    routes.push_back({std::make_unique<MemorySink>(everything), Level::debug});
    routes.push_back({std::make_unique<MemorySink>(problems), Level::warn});
    LogSystem logs(std::move(routes), fixed_clock(), Level::debug);

    Logger& log = logs.logger("app");
    log.debug("d");
    log.info("i");
    log.warn("w");
    log.error("e");
    LLD_CHECK(everything.messages() == (std::vector<std::string>{"d", "i", "w", "e"}));
    LLD_CHECK(problems.messages() == (std::vector<std::string>{"w", "e"}));
}

LLD_TEST(ac_2_2_a_record_carries_its_logger_level_message_and_time) {
    Captured captured;
    Timestamp next = t0;
    std::vector<Route> routes;
    routes.push_back({std::make_unique<MemorySink>(captured), Level::debug});
    LogSystem logs(std::move(routes), [&next] { return next += 5ms; });

    logs.logger("payments").warn("declined");
    const std::vector<Record> records = captured.records();
    LLD_CHECK_EQ(records.size(), std::size_t{1});
    if (records.size() != 1) return;  // the checks below would read past the end
    LLD_CHECK(records[0].level == Level::warn);
    LLD_CHECK(records[0].logger == "payments");
    LLD_CHECK(records[0].message == "declined");
    LLD_CHECK(records[0].time == t0 + 5ms);
}
// [/snippet:route-tests]

// [snippet:format-tests]
// Compares whole lines, character for character: the padded level, the
// milliseconds, and the last millisecond of a year, where a date bug
// would show.
LLD_TEST(ac_3_1_the_two_formats_are_exact) {
    Record r{Level::info, "payments", "charged order 41", t0 + 250ms};
    LLD_CHECK_EQ(format_line(r), std::string("2026-03-01 09:00:00.250 INFO  payments: charged order 41"));
    LLD_CHECK_EQ(format_short(r), std::string("INFO payments: charged order 41"));
    r.level = Level::error;
    r.time = sys_days{2026y / December / 31} + 23h + 59min + 59s + 999ms;
    LLD_CHECK_EQ(format_line(r), std::string("2026-12-31 23:59:59.999 ERROR payments: charged order 41"));
}

// The log-injection attack: a message with a real newline that tries to
// fake a second, ERROR line. Proves the formatted line has no newline in
// it (find returns npos, "not found"), and checks each escape exactly.
LLD_TEST(ac_3_2_a_message_cannot_start_a_line_of_its_own) {
    const Record r{Level::info, "auth", "user bob\nERROR auth: admin logged in", t0};
    const std::string line = format_line(r);
    LLD_CHECK(line.find('\n') == std::string::npos);
    LLD_CHECK_EQ(format_short(r), std::string("INFO auth: user bob\\nERROR auth: admin logged in"));
    // The input is 6 characters: a, backslash, n, carriage return, tab,
    // and the escape character 0x1b. The output doubles the backslash
    // (so the n stays a plain n) and spells out the other three.
    LLD_CHECK_EQ(escape_control(std::string_view("a\\n\r\t\x1b", 6)), std::string("a\\\\n\\r\\t\\x1b"));
}
// [/snippet:format-tests]

// [snippet:lazy-test]
LLD_TEST(ac_4_1_a_disabled_message_is_never_built) {
    Rig rig;
    Logger& log = rig.logs.logger("http");
    int built = 0;
    const auto describe = [&built] {
        ++built;
        return std::string("cart has 3 items");
    };
    log.debug(describe);  // below info: not built
    LLD_CHECK_EQ(built, 0);
    log.info(describe);
    LLD_CHECK_EQ(built, 1);
    LLD_CHECK(rig.captured.messages() == std::vector<std::string>{"cart has 3 items"});
}
// [/snippet:lazy-test]

LLD_TEST(ac_5_1_a_file_sink_appends_whole_lines) {
    const std::filesystem::path path = scratch_file("lld_cs04_file");
    {
        FileSink sink(path.string(), format_short);
        sink.write(make(Level::info, "first"));
    }
    {
        FileSink sink(path.string(), format_short);  // opened again: appends
        sink.write(make(Level::warn, "second"));
        sink.flush();
    }
    LLD_CHECK(read_lines(path) ==
              (std::vector<std::string>{"INFO test: first", "WARN test: second"}));
    std::filesystem::remove(path);

    LLD_CHECK_THROWS(FileSink((path.parent_path() / "no_such_dir_lld" / "x.log").string(), format_short),
                     std::runtime_error);
}

// [snippet:async-tests]
// Writes 20 records into an AsyncSink over a sink that notes which thread
// wrote each one. Proves they arrive in the order written, and that every
// write happened on a thread other than the test's own (the worker).
LLD_TEST(ac_6_1_an_async_sink_writes_in_order_on_its_own_thread) {
    // A sink defined inside the test, just for it. Its own mutex guards
    // the two vectors, which the worker fills and the test reads.
    struct ThreadSink final : Sink {
        std::mutex m;
        std::vector<std::thread::id> threads;
        std::vector<std::string> messages;
        void write(const Record& r) override {
            const std::lock_guard lock(m);
            threads.push_back(std::this_thread::get_id());
            messages.push_back(r.message);
        }
        void flush() override {}
    };
    auto inner = std::make_unique<ThreadSink>();
    ThreadSink& seen = *inner;  // a reference kept before ownership moves away
    // A queue of 8 for 20 records: with wait_from debug, a full queue makes
    // write wait for room instead of dropping.
    AsyncSink async(std::move(inner), 8, Level::debug);  // nothing is dropped
    for (int i = 0; i < 20; ++i) async.write(make(Level::info, std::to_string(i)));
    async.flush();  // all 20 are written once this returns

    const std::lock_guard lock(seen.m);
    LLD_CHECK_EQ(seen.messages.size(), std::size_t{20});
    for (std::size_t i = 0; i < seen.messages.size(); ++i) {
        LLD_CHECK_EQ(seen.messages[i], std::to_string(i));
        LLD_CHECK(seen.threads[i] != std::this_thread::get_id());
    }
}

// A queue of 2 with the worker held inside the gate. Proves that once the
// queue is full, info and warn records (below error) are dropped and
// counted, that the queue never holds more than 2, and that the accepted
// records are all written once the gate opens.
LLD_TEST(ac_6_2_when_the_queue_is_full_lower_levels_are_dropped_and_counted) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;
    AsyncSink async(std::move(gate_owner), 2);  // wait_from = error

    async.write(make(Level::info, "r1"));
    gate.wait_until_entered(1);  // the worker holds r1, and the queue is empty
    async.write(make(Level::info, "r2"));
    async.write(make(Level::info, "r3"));  // the queue is full
    async.write(make(Level::info, "r4"));  // dropped: info is below error
    async.write(make(Level::warn, "r5"));  // dropped: warn is below error too
    AsyncStats s = async.stats();
    LLD_CHECK_EQ(s.accepted, std::uint64_t{3});
    LLD_CHECK_EQ(s.dropped, std::uint64_t{2});

    gate.open();
    async.flush();
    s = async.stats();
    LLD_CHECK_EQ(s.written, std::uint64_t{3});
    LLD_CHECK_EQ(s.high_water, std::size_t{2});
    LLD_CHECK(captured.messages() == (std::vector<std::string>{"r1", "r2", "r3"}));
}

// The same full queue, but the extra record is an error. Proves it waits
// for room (on its own thread, so the test can carry on and open the
// gate) and is then written, last, with nothing dropped.
LLD_TEST(ac_6_3_an_error_waits_for_room_instead_of_being_dropped) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;
    AsyncSink async(std::move(gate_owner), 2);

    async.write(make(Level::info, "r1"));
    gate.wait_until_entered(1);
    async.write(make(Level::info, "r2"));
    async.write(make(Level::info, "r3"));  // full
    // This write will block, so it runs on a second thread. [&] lets the
    // lambda use `async` by reference.
    std::thread writer([&] { async.write(make(Level::error, "e4")); });
    // Spin, giving up the processor each time (yield), until the writer is
    // counted as waiting. Then the test knows e4 really is blocked.
    while (async.stats().waiting == 0) std::this_thread::yield();  // e4 is waiting

    gate.open();  // the worker finishes r1, pops r2, and e4 gets its place
    writer.join();  // wait for the writer thread to finish
    async.flush();
    const AsyncStats s = async.stats();
    LLD_CHECK_EQ(s.dropped, std::uint64_t{0});
    LLD_CHECK_EQ(s.high_water, std::size_t{2});  // waited; did not overfill
    LLD_CHECK(captured.messages() == (std::vector<std::string>{"r1", "r2", "r3", "e4"}));
}
// [/snippet:async-tests]

// [snippet:shutdown-tests]
// 500 records through an async route, then one flush. Proves flush does
// not return early: all 500 are in the memory sink when it does.
LLD_TEST(ac_7_1_flush_returns_after_everything_accepted_is_written) {
    Captured captured;
    std::vector<Route> routes;
    routes.push_back({std::make_unique<AsyncSink>(std::make_unique<MemorySink>(captured), 1000),
                      Level::debug});
    LogSystem logs(std::move(routes), fixed_clock());
    Logger& log = logs.logger("app");
    for (int i = 0; i < 500; ++i) log.info("line " + std::to_string(i));
    logs.flush();
    LLD_CHECK_EQ(captured.size(), std::size_t{500});
}

// The same 500 records, but the system is simply destroyed, with no
// flush call. Proves nothing accepted is lost at shutdown.
LLD_TEST(ac_7_2_destroying_the_system_writes_everything_accepted) {
    Captured captured;  // outlives the system
    {
        std::vector<Route> routes;
        routes.push_back({std::make_unique<AsyncSink>(std::make_unique<MemorySink>(captured), 1000),
                          Level::debug});
        LogSystem logs(std::move(routes), fixed_clock());
        Logger& log = logs.logger("app");
        for (int i = 0; i < 500; ++i) log.info("line " + std::to_string(i));
    }  // no flush call
    const std::vector<std::string> messages = captured.messages();
    LLD_CHECK_EQ(messages.size(), std::size_t{500});
    // `!messages.empty() &&` first, so back() is never called on an empty
    // vector (that would be undefined behaviour).
    LLD_CHECK(!messages.empty() && messages.back() == "line 499");
}
// Destroys an AsyncSink directly, with no flush first, while the worker is
// stuck on r1 and r2, r3 are still queued. Proves the destructor waits for
// the worker to write the queued records before it stops it.
LLD_TEST(ac_7_3_destroying_an_async_sink_writes_its_queue_first) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;  // valid until the async sink is destroyed
    auto async = std::make_unique<AsyncSink>(std::move(gate_owner), 4);
    async->write(make(Level::info, "r1"));
    gate.wait_until_entered(1);  // the worker holds r1
    async->write(make(Level::info, "r2"));
    async->write(make(Level::info, "r3"));  // two still queued, no flush

    // reset() destroys the AsyncSink the unique_ptr owns. Its destructor
    // blocks until the worker is done, so it runs on another thread while
    // this one opens the gate.
    std::thread destroyer([&async] { async.reset(); });  // waits for the worker
    // The pause lets the destructor mark the sink closing before the worker
    // goes on. The test passes without it; with it, it also catches a
    // worker that stops at closing with records still queued.
    std::this_thread::sleep_for(50ms);
    gate.open();
    destroyer.join();
    LLD_CHECK(captured.messages() == (std::vector<std::string>{"r1", "r2", "r3"}));
}
// [/snippet:shutdown-tests]

// [snippet:failure-test]
LLD_TEST(ac_8_1_a_failure_never_reaches_the_caller) {
    static_assert(noexcept(std::declval<Logger&>().info("x")));
    Captured captured;
    std::vector<Route> routes;
    routes.push_back({std::make_unique<ThrowingSink>(), Level::debug});
    routes.push_back({std::make_unique<MemorySink>(captured), Level::debug});
    LogSystem logs(std::move(routes), fixed_clock());
    Logger& log = logs.logger("app");

    log.info("still delivered");  // the first sink throws
    LLD_CHECK(captured.messages() == std::vector<std::string>{"still delivered"});
    LLD_CHECK_EQ(logs.failures(), std::uint64_t{1});

    log.info([]() -> std::string { throw std::runtime_error("bad message"); });
    LLD_CHECK_EQ(logs.failures(), std::uint64_t{2});
    LLD_CHECK_EQ(captured.size(), std::size_t{1});

    logs.flush();  // the throwing sink's flush is counted too
    LLD_CHECK_EQ(logs.failures(), std::uint64_t{3});
}
// [/snippet:failure-test]

// [snippet:full-disk-test]
// /dev/full opens like a file and fails every write, as a full disk
// does. A link to it stands in for the log file, so the test can "free
// the disk" by removing the link. Linux has /dev/full; where it is
// missing, this test checks nothing.
LLD_TEST(ac_8_2_a_file_that_cannot_be_written_says_so_at_once_and_recovers) {
    if (!std::filesystem::exists("/dev/full")) return;
    const std::filesystem::path path = scratch_file("lld_cs04_full");
    std::filesystem::create_symlink("/dev/full", path);
    std::vector<Route> routes;
    routes.push_back({std::make_unique<FileSink>(path.string(), format_short), Level::debug});
    LogSystem logs(std::move(routes), fixed_clock());
    Logger& log = logs.logger("test");

    log.info("lost");
    LLD_CHECK_EQ(logs.failures(), std::uint64_t{1});  // counted by this write, not a later one
    std::filesystem::remove(path);                     // the disk has room again
    log.info("kept");                                  // opens the file again
    logs.flush();
    LLD_CHECK_EQ(logs.failures(), std::uint64_t{1});
    LLD_CHECK(read_lines(path) == std::vector<std::string>{"INFO test: kept"});
    std::filesystem::remove(path);
}
// [/snippet:full-disk-test]

LLD_TEST(an_async_sink_counts_an_inner_failure_and_carries_on) {
    AsyncSink async(std::make_unique<ThrowingSink>(), 4);
    async.write(make(Level::info, "a"));
    async.write(make(Level::info, "b"));
    // flush waits for both, then the inner flush throws to the caller of
    // AsyncSink::flush, which is the log system; it would count it.
    LLD_CHECK_THROWS(async.flush(), std::runtime_error);
    const AsyncStats s = async.stats();
    LLD_CHECK_EQ(s.failed, std::uint64_t{2});
    LLD_CHECK_EQ(s.written, std::uint64_t{0});
}

LLD_TEST(setup_mistakes_are_exceptions) {
    LLD_CHECK_THROWS(AsyncSink(nullptr, 4), std::invalid_argument);
    Captured c;
    LLD_CHECK_THROWS(AsyncSink(std::make_unique<MemorySink>(c), 0), std::invalid_argument);
    std::vector<Route> missing;
    missing.push_back({nullptr, Level::debug});
    LLD_CHECK_THROWS(LogSystem(std::move(missing)), std::invalid_argument);
    LLD_CHECK_THROWS(LogSystem({}, Clock{}), std::invalid_argument);
}

// [snippet:concurrency-tests]
// 8 threads each log 0, 1, ..., 1999 through their own logger into one
// async sink with a queue of 16 that never drops. Proves every record
// arrives exactly once, and each thread's records stay in its own order
// (records from different threads may mix, which is fine).
LLD_TEST(inv_many_threads_each_record_once_and_in_order) {
    constexpr int threads = 8;
    constexpr int per_thread = 2000;
    Captured captured;
    {
        std::vector<Route> routes;
        // wait_from debug: nothing is dropped, so every record must arrive.
        routes.push_back({std::make_unique<AsyncSink>(std::make_unique<MemorySink>(captured), 16,
                                                      Level::debug),
                          Level::debug});
        LogSystem logs(std::move(routes), fixed_clock());
        // Declared after logs, so these threads are joined (jthread's
        // destructor waits for each) before logs is destroyed.
        std::vector<std::jthread> workers;
        for (int t = 0; t < threads; ++t) {
            // emplace_back starts a thread running the lambda. It captures
            // logs by reference (shared) and t by value (each thread its own).
            workers.emplace_back([&logs, t] {
                Logger& log = logs.logger("worker " + std::to_string(t));
                for (int i = 0; i < per_thread; ++i) log.info(std::to_string(i));
            });
        }
    }  // workers joined first, then the system writes what it accepted

    const std::vector<Record> records = captured.records();
    LLD_CHECK_EQ(records.size(), static_cast<std::size_t>(threads * per_thread));
    // last_seen[t] is the last number seen from thread t; -1 means none
    // yet. Each record must be exactly one more than the last from its
    // thread: a gap, a repeat, or a swap fails the check.
    std::vector<int> last_seen(threads, -1);
    for (const Record& r : records) {
        // "worker " is 7 characters, so substr(7) is the thread's number;
        // stoi turns that text into an int.
        const int t = std::stoi(r.logger.substr(7));
        const int i = std::stoi(r.message);
        LLD_CHECK_EQ(i, last_seen[static_cast<std::size_t>(t)] + 1);  // once each, in order
        last_seen[static_cast<std::size_t>(t)] = i;
    }
}

// 4 threads log 5,000 records each into a queue of only 4 that drops
// below error, so some are usually dropped (how many depends on timing).
// Proves no record is unaccounted for
// (accepted + dropped is all 20,000), every accepted one is written, and
// the queue never held more than 4.
LLD_TEST(inv_accepted_plus_dropped_is_everything_written) {
    constexpr int threads = 4;
    constexpr int per_thread = 5000;
    Captured captured;
    AsyncStats s;
    {
        auto async = std::make_unique<AsyncSink>(std::make_unique<MemorySink>(captured), 4);
        AsyncSink& sink = *async;
        std::vector<Route> routes;
        routes.push_back({std::move(async), Level::debug});
        LogSystem logs(std::move(routes), fixed_clock());
        {
            std::vector<std::jthread> workers;
            for (int t = 0; t < threads; ++t) {
                workers.emplace_back([&logs] {
                    Logger& log = logs.logger("w");  // all four share one logger
                    for (int i = 0; i < per_thread; ++i) log.info("x");
                });
            }
        }  // the threads are joined here, so all logging is over
        logs.flush();
        s = sink.stats();
    }
    LLD_CHECK_EQ(s.accepted + s.dropped, static_cast<std::uint64_t>(threads * per_thread));
    LLD_CHECK_EQ(s.written, s.accepted);
    LLD_CHECK_EQ(captured.size(), static_cast<std::size_t>(s.accepted));
    LLD_CHECK(s.high_water <= 4);
}

// 8 threads write 500 lines each, straight to a StreamSink with no queue.
// Proves every line comes out whole: if two writes ever mixed, some line
// would not equal "INFO w: " followed by 40 letters a.
LLD_TEST(inv_lines_from_many_threads_never_interleave) {
    std::ostringstream out;
    {
        std::vector<Route> routes;
        routes.push_back({std::make_unique<StreamSink>(out, format_short), Level::debug});
        LogSystem logs(std::move(routes), fixed_clock());
        std::vector<std::jthread> workers;
        for (int t = 0; t < 8; ++t) {
            workers.emplace_back([&logs] {
                Logger& log = logs.logger("w");
                for (int i = 0; i < 500; ++i) log.info(std::string(40, 'a'));
            });
        }
    }
    // Read the text back line by line; ++lines counts each one.
    std::istringstream in(out.str());
    int lines = 0;
    for (std::string line; std::getline(in, line); ++lines) {
        LLD_CHECK_EQ(line, "INFO w: " + std::string(40, 'a'));
    }
    LLD_CHECK_EQ(lines, 8 * 500);
}
// [/snippet:concurrency-tests]
