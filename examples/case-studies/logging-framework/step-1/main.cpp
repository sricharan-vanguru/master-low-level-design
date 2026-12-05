// A small service that logs: a console for people (warnings and above,
// short lines) and a "file" for everything, written by an async sink.
// The file is a string here so the demo can print it; FileSink is tested.

#include <chrono>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "async_sink.hpp"
#include "format.hpp"
#include "log_system.hpp"
#include "sinks.hpp"

using namespace logging;
using namespace std::chrono;

// [snippet:component]
// A component gets the logger it needs. It does not know about sinks,
// formats, or where the log system lives.
// It keeps a reference, not a copy: the LogSystem owns the logger and
// must outlive the service.
class PaymentService {
public:
    explicit PaymentService(Logger& log) : log_(log) {}

    // A pretend charge: more than 500.00 is declined (a warning), anything
    // else succeeds (info). The ' in 50'000 only groups digits, like a
    // comma; it is the number 50000.
    bool charge(int order, int cents) {
        if (cents > 50'000) {
            // The message string is built here, in the caller, before warn
            // is entered, even if the level were off.
            log_.warn("card declined for order " + std::to_string(order));
            return false;
        }
        log_.info("charged order " + std::to_string(order));
        return true;
    }

private:
    Logger& log_;  // not owned
};
// [/snippet:component]

// [snippet:demo]
int main() {
    std::ostringstream file_text;  // outlives the system that writes to it

    // A clock that moves 250 ms per record, so the output is the same on
    // every run. A real program passes system_now, the default. This one
    // changes next with no lock, so it is safe only because one thread
    // logs here.
    // 2026y / March / 1 is a C++20 calendar date; sys_days turns it into a
    // point in time, and + 9h makes it 09:00 UTC. 250ms and 9h are
    // duration literals from std::chrono.
    Timestamp next = sys_days{2026y / March / 1} + 9h;
    // The lambda captures `next` by reference ([&next]), so each call
    // returns the current value and moves the shared variable on by 250 ms.
    Clock clock = [&next] {
        const Timestamp now = next;
        next += 250ms;
        return now;
    };

    // The inner braces make a scope: everything made inside it is
    // destroyed at its closing brace, before the file text is printed.
    {
        // The file route: an AsyncSink that owns a StreamSink writing full
        // lines into file_text, with room for 64 waiting records.
        auto async = std::make_unique<AsyncSink>(
            std::make_unique<StreamSink>(file_text, format_line), 64);
        // A reference kept so main can read the stats later. std::move
        // below hands ownership to the routes; the object itself does not
        // move, so this reference still points at it.
        AsyncSink& file = *async;  // valid while the system owns it

        std::vector<Route> routes;
        // Each {sink, min} builds a Route. The console wants warn and up.
        routes.push_back({std::make_unique<StreamSink>(std::cout, format_short), Level::warn});
        // `async` is empty after this move; the route owns the sink now.
        routes.push_back({std::move(async), Level::debug});
        LogSystem logs(std::move(routes), clock);  // the system owns both routes now

        // Two loggers, made on first use at the default level, info.
        Logger& http = logs.logger("http");
        PaymentService payments(logs.logger("payments"));

        std::cout << "-- console: warnings and above\n";
        payments.charge(41, 1'999);
        payments.charge(42, 80'000);

        // A lazy message: `built` counts how many times the lambda ran,
        // which shows whether a disabled debug line was ever built.
        int built = 0;
        const auto describe = [&built] {
            ++built;
            return std::string("GET /cart took 12 ms");
        };
        http.debug(describe);  // http is at info: the lambda is not called
        const int built_at_info = built;
        logs.logger("http").set_level(Level::debug);  // the same logger
        http.debug(describe);  // now enabled: called once, and logged

        // A message with a real newline in it; the formatters escape it.
        logs.logger("payments").error("refund failed for order 40\nINFO payments: refund ok");

        // Wait for the worker to write everything accepted so far, so the
        // stats below are final.
        logs.flush();
        const AsyncStats s = file.stats();
        std::cout << "-- debug message built " << built_at_info << " time(s) at INFO, "
                  << built - built_at_info << " at DEBUG\n";
        std::cout << "-- async sink: accepted " << s.accepted << ", written " << s.written
                  << ", dropped " << s.dropped << ", failed " << s.failed << '\n';
        std::cout << "-- log failures: " << logs.failures() << '\n';
    }  // payments, then logs: sinks flushed, the async sink's thread stopped

    std::cout << "-- the file: everything, full format\n" << file_text.str();
}
// [/snippet:demo]
