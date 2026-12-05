// Step 2: every step 1 test, plus fields, JSON lines, and the rotating
// file sink. Tests are named after the acceptance criteria on the CS-04
// page.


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
#include <variant>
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
const Timestamp t0 = sys_days{2026y / March / 1} + 9h;

Clock fixed_clock() {
    return [] { return t0; };
}

Record make(Level level, std::string message) {
    return Record{level, "test", std::move(message), t0, {}};
}

// One memory sink at a given minimum level, in a log system of its own.
struct Rig {
    Captured captured;  // declared first, so it outlives the system
    LogSystem logs;

    explicit Rig(Level sink_min = Level::debug, Level default_level = Level::info)
        : logs(routes(captured, sink_min), fixed_clock(), default_level) {}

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

// A new, empty directory for one test, removed with everything in it.
struct ScratchDir {
    std::filesystem::path path = scratch_file("lld_cs04_dir");
    ScratchDir() { std::filesystem::create_directory(path); }
    ~ScratchDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
    }
    ScratchDir(const ScratchDir&) = delete;
    ScratchDir& operator=(const ScratchDir&) = delete;
};

Record numbered_line(int n) { return make(Level::info, "line " + std::to_string(n)); }


}  // namespace

// [snippet:level-tests]
LLD_TEST(ac_1_1_a_logger_passes_records_at_or_above_its_level) {
    Rig rig;  // loggers start at info
    Logger& log = rig.logs.logger("payments");
    log.debug("not kept");
    log.info("kept 1");
    log.warn("kept 2");
    log.error("kept 3");
    LLD_CHECK(rig.captured.messages() == (std::vector<std::string>{"kept 1", "kept 2", "kept 3"}));
}

LLD_TEST(ac_1_2_the_same_name_gives_the_same_logger) {
    Rig rig;
    Logger& a = rig.logs.logger("http");
    Logger& b = rig.logs.logger("http");
    LLD_CHECK(&a == &b);
    LLD_CHECK(&a != &rig.logs.logger("payments"));
    LLD_CHECK(a.name() == "http");
}

LLD_TEST(ac_1_3_a_level_can_change_while_the_program_runs) {
    Rig rig(Level::debug, Level::warn);
    Logger& log = rig.logs.logger("http");
    LLD_CHECK(log.level() == Level::warn);
    log.info("before");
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
LLD_TEST(ac_3_1_the_two_formats_are_exact) {
    Record r{Level::info, "payments", "charged order 41", t0 + 250ms, {}};
    LLD_CHECK_EQ(format_line(r), std::string("2026-03-01 09:00:00.250 INFO  payments: charged order 41"));
    LLD_CHECK_EQ(format_short(r), std::string("INFO payments: charged order 41"));
    r.level = Level::error;
    r.time = sys_days{2026y / December / 31} + 23h + 59min + 59s + 999ms;
    LLD_CHECK_EQ(format_line(r), std::string("2026-12-31 23:59:59.999 ERROR payments: charged order 41"));
}

LLD_TEST(ac_3_2_a_message_cannot_start_a_line_of_its_own) {
    const Record r{Level::info, "auth", "user bob\nERROR auth: admin logged in", t0, {}};
    const std::string line = format_line(r);
    LLD_CHECK(line.find('\n') == std::string::npos);
    LLD_CHECK_EQ(format_short(r), std::string("INFO auth: user bob\\nERROR auth: admin logged in"));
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
LLD_TEST(ac_6_1_an_async_sink_writes_in_order_on_its_own_thread) {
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
    ThreadSink& seen = *inner;
    AsyncSink async(std::move(inner), 8, Level::debug);  // nothing is dropped
    for (int i = 0; i < 20; ++i) async.write(make(Level::info, std::to_string(i)));
    async.flush();

    const std::lock_guard lock(seen.m);
    LLD_CHECK_EQ(seen.messages.size(), std::size_t{20});
    for (std::size_t i = 0; i < seen.messages.size(); ++i) {
        LLD_CHECK_EQ(seen.messages[i], std::to_string(i));
        LLD_CHECK(seen.threads[i] != std::this_thread::get_id());
    }
}

LLD_TEST(ac_6_2_when_the_queue_is_full_lower_levels_are_dropped_and_counted) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;
    AsyncSink async(std::move(gate_owner), 2);  // wait_from = error

    async.write(make(Level::info, "r1"));
    gate.wait_until_entered(1);  // the worker holds r1, and the queue is empty
    async.write(make(Level::info, "r2"));
    async.write(make(Level::info, "r3"));  // the queue is full
    async.write(make(Level::info, "r4"));
    async.write(make(Level::warn, "r5"));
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

LLD_TEST(ac_6_3_an_error_waits_for_room_instead_of_being_dropped) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;
    AsyncSink async(std::move(gate_owner), 2);

    async.write(make(Level::info, "r1"));
    gate.wait_until_entered(1);
    async.write(make(Level::info, "r2"));
    async.write(make(Level::info, "r3"));  // full
    std::thread writer([&] { async.write(make(Level::error, "e4")); });
    while (async.stats().waiting == 0) std::this_thread::yield();  // e4 is waiting

    gate.open();
    writer.join();
    async.flush();
    const AsyncStats s = async.stats();
    LLD_CHECK_EQ(s.dropped, std::uint64_t{0});
    LLD_CHECK_EQ(s.high_water, std::size_t{2});  // waited; did not overfill
    LLD_CHECK(captured.messages() == (std::vector<std::string>{"r1", "r2", "r3", "e4"}));
}
// [/snippet:async-tests]

// [snippet:shutdown-tests]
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
    LLD_CHECK(!messages.empty() && messages.back() == "line 499");
}
LLD_TEST(ac_7_3_destroying_an_async_sink_writes_its_queue_first) {
    Captured captured;
    auto gate_owner = std::make_unique<GateSink>(captured);
    GateSink& gate = *gate_owner;  // valid until the async sink is destroyed
    auto async = std::make_unique<AsyncSink>(std::move(gate_owner), 4);
    async->write(make(Level::info, "r1"));
    gate.wait_until_entered(1);  // the worker holds r1
    async->write(make(Level::info, "r2"));
    async->write(make(Level::info, "r3"));  // two still queued, no flush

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

// [snippet:field-tests]
// LLD_TEST, LLD_CHECK, LLD_CHECK_EQ, and LLD_CHECK_THROWS come from the
// site's test header, lld_test.hpp, as in step 1. Rig (a log system with
// one memory sink, rig.captured) and make (a record from logger "test")
// are the step 1 fixtures.

// Logs one record with an int, a string literal, and a bool. Proves the
// three fields arrive in order, and that each value holds the right kind:
// std::holds_alternative<T>(v) is true if the variant v holds a T now.
// The middle check is the Field("card", "visa") trap: it must be text.
LLD_TEST(ac_9_1_fields_travel_with_the_record_and_keep_their_kind) {
    Rig rig;
    rig.logs.logger("payments").warn("card declined",
                                     {{"order", 42}, {"card", "visa"}, {"retry", false}});
    const std::vector<Record> records = rig.captured.records();
    LLD_CHECK_EQ(records.size(), std::size_t{1});
    // A failed check does not stop the test, so return before indexing a
    // vector that is too short.
    if (records.size() != 1) return;
    LLD_CHECK(records[0].fields ==
              (std::vector<Field>{{"order", 42}, {"card", "visa"}, {"retry", false}}));
    if (records[0].fields.size() != 3) return;

    LLD_CHECK(std::holds_alternative<std::int64_t>(records[0].fields[0].value));
    LLD_CHECK(std::holds_alternative<std::string>(records[0].fields[1].value));  // not bool
    LLD_CHECK(std::holds_alternative<bool>(records[0].fields[2].value));
}

// The record goes through an AsyncSink's queue (a copy, on another
// thread). Proves the fields are copied with it, not lost.
LLD_TEST(ac_9_2_an_async_sink_carries_the_fields) {
    Captured captured;
    {
        std::vector<Route> routes;
        routes.push_back({std::make_unique<AsyncSink>(std::make_unique<MemorySink>(captured), 4),
                          Level::debug});
        LogSystem logs(std::move(routes), fixed_clock());
        logs.logger("app").info("saved", {{"bytes", 512}});
    }  // destroying the system writes the queued record first
    const std::vector<Record> records = captured.records();
    LLD_CHECK_EQ(records.size(), std::size_t{1});
    if (records.size() != 1) return;
    LLD_CHECK(records[0].fields == (std::vector<Field>{{"bytes", 512}}));
}

// Exact text lines with fields, then the tricky keys and values. R"(...)"
// is a raw string literal: everything between R"( and )" is taken as it
// is, so the quotes and backslashes in the expected text need no escapes.
LLD_TEST(ac_9_3_text_lines_show_fields_as_key_value) {
    const Record r{Level::warn, "payments", "card declined", t0,
                   {{"order", 42}, {"card", "visa"}, {"retry", false}, {"note", "two words"}}};
    LLD_CHECK_EQ(format_short(r), std::string(R"(WARN payments: card declined order=42 card=visa retry=false note="two words")"));
    LLD_CHECK_EQ(format_line(r), std::string(R"(2026-03-01 09:00:00.000 WARN  payments: card declined order=42 card=visa retry=false note="two words")"));

    // A key or a value cannot add a field of its own, or end the line.
    // The space and '=' in a key become '_'. A value with '=' is quoted.
    // Quotes in a value are escaped and its newline becomes backslash, n.
    // An empty key becomes "_", an empty value "", and -5 stays a number.
    LLD_CHECK_EQ(format_fields({{"user id=7", "bob"}}), std::string(" user_id_7=bob"));
    LLD_CHECK_EQ(format_fields({{"user", "role=admin"}}), std::string(R"( user="role=admin")"));
    LLD_CHECK_EQ(format_fields({{"note", "say \"hi\"\n"}}), std::string(R"( note="say \"hi\"\n")"));
    LLD_CHECK_EQ(format_fields({{"", ""}, {"delta", -5}}), std::string(R"( _="" delta=-5)"));
}

// The same record as text and as JSON. In text, "order=99" in the message
// and a field named "message" look like real fields; in JSON, the message
// and the fields object are separate, so a program reads them correctly.
// Then json_string's escapes, and a record with no fields ("fields":{}).
LLD_TEST(ac_9_4_json_lines_are_exact_and_cannot_be_confused) {
    // In text, the message can look like a field: a person can tell, a
    // program cannot.
    const Record r{Level::info, "payments", "charged order=99", t0 + 250ms,
                   {{"order", 41}, {"message", "a field, not the message"}}};
    LLD_CHECK_EQ(format_short(r), std::string(R"(INFO payments: charged order=99 order=41 message="a field, not the message")"));
    LLD_CHECK_EQ(format_json(r), std::string(R"({"time":"2026-03-01T09:00:00.250Z","level":"INFO","logger":"payments","message":"charged order=99","fields":{"order":41,"message":"a field, not the message"}})"));

    LLD_CHECK_EQ(json_string("say \"hi\"\n\\ \x01"), std::string(R"("say \"hi\"\n\\ \u0001")"));
    const Record plain{Level::debug, "app", "", t0, {}};
    LLD_CHECK_EQ(format_json(plain), std::string(R"({"time":"2026-03-01T09:00:00.000Z","level":"DEBUG","logger":"app","message":"","fields":{}})"));
}
// [/snippet:field-tests]

// [snippet:rotation-tests]
// Two helpers from this file: ScratchDir makes a new, empty temporary
// directory and its destructor deletes it with everything inside, so
// each test starts clean and leaves nothing behind. numbered_line(n)
// makes the record "line n" from logger "test".

// "INFO test: line 1\n" is 18 bytes, so a 36-byte file holds exactly two.
// Seven lines with keep 2: line 3 starts a new file, so do 5 and 7, and
// the oldest file falls off the end. The limit is exactly two lines, so a
// sink that rotated when a line would only fill the file would fail here.
LLD_TEST(ac_10_1_a_rotating_sink_keeps_at_most_keep_old_files) {
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    {
        RotatingFileSink sink(log, format_short, 36, 2);
        for (int n = 1; n <= 7; ++n) sink.write(numbered_line(n));
    }
    LLD_CHECK(read_lines(log) == std::vector<std::string>{"INFO test: line 7"});
    LLD_CHECK(read_lines(dir.path / "app.log.1") ==
              (std::vector<std::string>{"INFO test: line 5", "INFO test: line 6"}));
    LLD_CHECK(read_lines(dir.path / "app.log.2") ==
              (std::vector<std::string>{"INFO test: line 3", "INFO test: line 4"}));
    LLD_CHECK(!std::filesystem::exists(dir.path / "app.log.3"));  // lines 1 and 2 are gone
}

// A 42-byte line with a 20-byte limit. Proves it is written to the empty
// file (not refused, and the empty file is not rotated away first), and
// that the next line, which does not fit after it, starts a new file.
LLD_TEST(ac_10_2_a_line_longer_than_the_limit_gets_a_file_of_its_own) {
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    const std::string longer(30, 'z');
    {
        RotatingFileSink sink(log, format_short, 20, 2);
        sink.write(make(Level::info, longer));   // 42 bytes, into the empty file
        sink.write(make(Level::info, "short"));  // does not fit after it
    }
    LLD_CHECK(read_lines(log) == std::vector<std::string>{"INFO test: short"});
    LLD_CHECK(read_lines(dir.path / "app.log.1") == std::vector<std::string>{"INFO test: " + longer});
    LLD_CHECK(!std::filesystem::exists(dir.path / "app.log.2"));  // an empty file is not rotated
}

// Two lines, then a new sink on the same file, as after a restart. Proves
// the new sink starts from the 36 bytes already there: an 18-byte line
// would fit in an empty 40-byte file, but not after them, so it rotates.
LLD_TEST(ac_10_3_a_reopened_sink_counts_what_the_file_already_holds) {
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    {
        RotatingFileSink sink(log, format_short, 40, 1);
        sink.write(numbered_line(1));
        sink.write(numbered_line(2));
    }
    {
        RotatingFileSink sink(log, format_short, 40, 1);  // the file has 36 bytes
        sink.write(numbered_line(3));
    }
    LLD_CHECK(read_lines(log) == std::vector<std::string>{"INFO test: line 3"});
    LLD_CHECK(read_lines(dir.path / "app.log.1") ==
              (std::vector<std::string>{"INFO test: line 1", "INFO test: line 2"}));
}

// Makes a rotation fail, then removes the cause. Proves the failure is
// thrown (so the log system can count it), and that the next write, even
// a short one that would fit, finishes the rotation before it writes.
LLD_TEST(ac_10_4_a_failed_rotation_is_reported_and_tried_again) {
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    // A directory that is not empty, where app.log.1 should go: renaming a
    // file onto it fails, so the rotation throws.
    std::filesystem::create_directories(dir.path / "app.log.1" / "in_the_way");
    RotatingFileSink sink(log, format_short, 50, 1);
    sink.write(numbered_line(1));
    sink.write(numbered_line(2));  // 36 bytes
    // LLD_CHECK_THROWS(expression, type) fails unless the expression throws
    // that type (or one derived from it): std::filesystem::filesystem_error
    // is a kind of std::runtime_error.
    LLD_CHECK_THROWS(sink.write(numbered_line(3)), std::runtime_error);  // app.log cannot move
    std::filesystem::remove_all(dir.path / "app.log.1");
    // 13 bytes would fit beside the 36, but the failed rotation is finished first.
    sink.write(make(Level::info, "x"));
    sink.write(numbered_line(4));
    sink.flush();
    LLD_CHECK(read_lines(log) == (std::vector<std::string>{"INFO test: x", "INFO test: line 4"}));
    LLD_CHECK(read_lines(dir.path / "app.log.1") ==
              (std::vector<std::string>{"INFO test: line 1", "INFO test: line 2"}));
}

// app.log is a link to /dev/full, so every write to it fails like a full
// disk. Proves the failed write throws, and that the next write rotates
// the bad file away (the link becomes app.log.1) and writes to a new one.
LLD_TEST(ac_10_5_after_a_failed_write_the_next_one_starts_a_clean_file) {
    if (!std::filesystem::exists("/dev/full")) return;  // as in ac_8_2
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    // A symbolic link: an entry that points at another path, /dev/full.
    std::filesystem::create_symlink("/dev/full", log);
    RotatingFileSink sink(log, format_short, 1000, 2);
    LLD_CHECK_THROWS(sink.write(numbered_line(1)), std::runtime_error);
    sink.write(numbered_line(2));  // rotates: the full "file" moves to app.log.1
    LLD_CHECK(std::filesystem::is_symlink(dir.path / "app.log.1"));
    // Reading /dev/full never ends, so read app.log only once it is a file.
    LLD_CHECK(!std::filesystem::is_symlink(log));
    if (!std::filesystem::is_symlink(log))
        LLD_CHECK(read_lines(log) == std::vector<std::string>{"INFO test: line 2"});
}

// app.log is deleted behind the sink's back, then a line needs a rotation.
// Proves the rotation does not fail on the missing file: it simply starts
// a new app.log, and no app.log.1 appears.
LLD_TEST(a_rotation_with_no_current_file_starts_a_new_one) {
    ScratchDir dir;
    const std::filesystem::path log = dir.path / "app.log";
    RotatingFileSink sink(log, format_short, 36, 2);
    sink.write(numbered_line(1));
    sink.write(numbered_line(2));
    std::filesystem::remove(log);  // gone, as after a rotation that could not finish
    sink.write(numbered_line(3));  // nothing to move: a new app.log
    sink.flush();
    LLD_CHECK(read_lines(log) == std::vector<std::string>{"INFO test: line 3"});
    LLD_CHECK(!std::filesystem::exists(dir.path / "app.log.1"));
}
// [/snippet:rotation-tests]

LLD_TEST(rotating_sink_setup_mistakes_are_exceptions) {
    ScratchDir dir;
    LLD_CHECK_THROWS(RotatingFileSink(dir.path / "app.log", format_short, 0, 1), std::invalid_argument);
    LLD_CHECK_THROWS(RotatingFileSink(dir.path / "app.log", format_short, 100, 0), std::invalid_argument);
    LLD_CHECK_THROWS(RotatingFileSink(dir.path / "no_such_dir" / "app.log", format_short, 100, 1),
                     std::runtime_error);
}

// [snippet:concurrency-tests]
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
        std::vector<std::jthread> workers;
        for (int t = 0; t < threads; ++t) {
            workers.emplace_back([&logs, t] {
                Logger& log = logs.logger("worker " + std::to_string(t));
                for (int i = 0; i < per_thread; ++i) log.info(std::to_string(i));
            });
        }
    }  // workers joined first, then the system writes what it accepted

    const std::vector<Record> records = captured.records();
    LLD_CHECK_EQ(records.size(), static_cast<std::size_t>(threads * per_thread));
    std::vector<int> last_seen(threads, -1);
    for (const Record& r : records) {
        const int t = std::stoi(r.logger.substr(7));
        const int i = std::stoi(r.message);
        LLD_CHECK_EQ(i, last_seen[static_cast<std::size_t>(t)] + 1);  // once each, in order
        last_seen[static_cast<std::size_t>(t)] = i;
    }
}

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
                    Logger& log = logs.logger("w");
                    for (int i = 0; i < per_thread; ++i) log.info("x");
                });
            }
        }
        logs.flush();
        s = sink.stats();
    }
    LLD_CHECK_EQ(s.accepted + s.dropped, static_cast<std::uint64_t>(threads * per_thread));
    LLD_CHECK_EQ(s.written, s.accepted);
    LLD_CHECK_EQ(captured.size(), static_cast<std::size_t>(s.accepted));
    LLD_CHECK(s.high_water <= 4);
}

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
    std::istringstream in(out.str());
    int lines = 0;
    for (std::string line; std::getline(in, line); ++lines) {
        LLD_CHECK_EQ(line, "INFO w: " + std::string(40, 'a'));
    }
    LLD_CHECK_EQ(lines, 8 * 500);
}
// [/snippet:concurrency-tests]
