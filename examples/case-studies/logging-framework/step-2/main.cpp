// Step 2: the same service, now with fields. The console shows them as
// key=value; the "file" is JSON lines, one object per record, for a
// program to read. Then a rotating file sink in a scratch directory.

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "async_sink.hpp"
#include "format.hpp"
#include "log_system.hpp"
#include "sinks.hpp"

using namespace logging;
using namespace std::chrono;

// [snippet:component]
// The step 1 service, changed in two lines: the order and the amount are
// now fields, not digits inside the message, so a program can search for
// order 42 exactly.
class PaymentService {
public:
    explicit PaymentService(Logger& log) : log_(log) {}

    bool charge(int order, int cents) {
        if (cents > 50'000) {
            // Each {key, value} pair becomes a Field; the outer braces make
            // the std::vector<Field>. order and cents are ints and false is a
            // bool, so each value keeps its kind.
            log_.warn("card declined", {{"order", order}, {"cents", cents}, {"retry", false}});
            return false;
        }
        log_.info("charged", {{"order", order}, {"cents", cents}});
        return true;
    }

private:
    Logger& log_;  // not owned
};
// [/snippet:component]

namespace {

int count_lines(const std::filesystem::path& path) {
    std::ifstream in(path);
    int lines = 0;
    for (std::string text; std::getline(in, text);) ++lines;
    return lines;
}

// [snippet:rotation-demo]
// Writes 7 lines to a rotating sink with room for two lines a file and
// keep 2, then reports how many lines each file holds.
void show_rotation() {
    namespace fs = std::filesystem;  // a short local name for the namespace
    // A new directory in the system's temporary folder, with a random
    // number in its name so two runs at once do not share it. `/` on paths
    // joins them with the right separator.
    const fs::path dir =
        fs::temp_directory_path() / ("lld_cs04_demo_" + std::to_string(std::random_device{}()));
    fs::create_directory(dir);
    {
        // Each line is 30 bytes, so a 60-byte file holds two.
        // ("INFO jobs: finished job job=1" is 29 characters, plus the newline.)
        RotatingFileSink sink(dir / "app.log", format_short, 60, 2);
        for (int n = 1; n <= 7; ++n) {
            // Written straight to the sink, with no log system: level, logger
            // name, message, time ({} is 1970, and the short format leaves it
            // out), and one field, job=n.
            sink.write(Record{Level::info, "jobs", "finished job", {}, {{"job", n}}});
        }
    }  // the sink, and its open file, are closed here, before the counting
    std::cout << "-- rotating sink, 7 records, 60 bytes a file, keep 2\n";
    for (const char* name : {"app.log", "app.log.1", "app.log.2", "app.log.3"}) {
        if (fs::exists(dir / name)) {
            std::cout << name << ": " << count_lines(dir / name) << " line(s)\n";
        } else {
            std::cout << name << ": none\n";
        }
    }
    // Delete the directory and everything in it. Passing an error_code
    // picks the overload that reports failure there instead of throwing;
    // a demo has nothing useful to do if the cleanup fails.
    std::error_code ignored;
    fs::remove_all(dir, ignored);
}
// [/snippet:rotation-demo]

}  // namespace

// [snippet:demo]
int main() {
    std::ostringstream file_text;  // outlives the system that writes to it

    // As in step 1: a stepping clock, safe only because one thread logs.
    Timestamp next = sys_days{2026y / March / 1} + 9h;
    Clock clock = [&next] {
        const Timestamp now = next;
        next += 250ms;
        return now;
    };

    {
        // The same two routes as step 1. Only the file's formatter changed:
        // format_json instead of format_line. Nothing else knows.
        std::vector<Route> routes;
        routes.push_back({std::make_unique<StreamSink>(std::cout, format_short), Level::warn});
        routes.push_back({std::make_unique<AsyncSink>(
                              std::make_unique<StreamSink>(file_text, format_json), 64),
                          Level::debug});
        LogSystem logs(std::move(routes), clock);

        PaymentService payments(logs.logger("payments"));
        std::cout << "-- console: warnings and above, fields as key=value\n";
        payments.charge(41, 1'999);
        payments.charge(42, 80'000);
        // A forged line in the message, and a value with spaces and quotes:
        // the text format quotes it, and JSON escapes it.
        logs.logger("payments").error("refund failed\nINFO payments: refund ok",
                                      {{"order", 40}, {"reason", "bank said \"no\""}});
        logs.flush();
        std::cout << "-- log failures: " << logs.failures() << '\n';
    }

    std::cout << "-- the file: JSON lines\n" << file_text.str();
    show_rotation();
}
// [/snippet:demo]
