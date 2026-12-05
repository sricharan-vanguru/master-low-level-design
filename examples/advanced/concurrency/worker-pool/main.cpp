#include "worker_pool.hpp"

#include <chrono>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

namespace {

std::size_t count_words(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("nothing to count");
    }
    std::istringstream words(text);
    std::size_t count = 0;
    for (std::string word; words >> word;) {
        ++count;
    }
    return count;
}

}  // namespace

// [snippet:main]
int main() {
    // 1. Results and exceptions come back through futures. The pool's
    //    destructor runs every queued job, then joins its workers.
    // Declared outside the block, so the futures outlive the pool and can
    // be read after it is gone.
    std::vector<std::future<std::size_t>> counts;
    {
        work::WorkerPool pool(2);
        for (const std::string text : {"to be or not to be", "", "all done"}) {
            // [text] captures a copy of the string, so the job owns its
            // text and does not depend on the loop variable, which may be
            // gone before a worker runs the job. count_words("") throws.
            counts.push_back(pool.submit([text](std::stop_token) { return count_words(text); }));
        }
    }  // every job has finished here
    for (std::size_t i = 0; i < counts.size(); ++i) {
        try {
            // get() waits if needed (here every job is done), then returns
            // the result, or rethrows the exception the job threw.
            const std::size_t words = counts[i].get();  // rethrows the job's exception
            std::cout << "document " << i + 1 << ": " << words << " words\n";
        } catch (const std::invalid_argument& error) {
            std::cout << "document " << i + 1 << ": failed, " << error.what() << '\n';
        }
    }

    // 2. Shutting down without waiting for the queue.
    // A promise<void> carries no value, just "it happened": set_value()
    // makes its future ready, and a wait() on that future returns.
    std::promise<void> export_started;  // declared before the pool: outlives every job
    work::WorkerPool pool(1);
    // A long export that checks its stop token between chunks. The token is
    // the pool's cancel token, requested only by a discard shutdown.
    auto exported = pool.submit([&export_started](std::stop_token stop) {
        export_started.set_value();  // "the export is running now"
        while (!stop.stop_requested()) {
            std::this_thread::sleep_for(1ms);  // one chunk of a long export
        }
        return std::string("export stopped between chunks");
    });
    export_started.get_future().wait();  // the one worker is now busy
    std::vector<std::future<std::string>> reports;
    reports.push_back(pool.submit([](std::stop_token) { return std::string("report A"); }));
    reports.push_back(pool.submit([](std::stop_token) { return std::string("report B"); }));
    std::cout << "jobs queued behind the export: " << pool.queued() << '\n';

    // Drops both reports, asks the export to stop, and returns once the
    // export has seen the request, returned, and its worker has been joined.
    pool.shutdown(work::Shutdown::discard_queued);
    std::cout << exported.get() << '\n';
    for (auto& report : reports) {
        try {
            std::cout << report.get() << '\n';
        } catch (const std::future_error& error) {
            // A job destroyed without running leaves its future with this
            // error code.
            const bool dropped = error.code() == std::future_errc::broken_promise;
            std::cout << (dropped ? "a queued report was dropped" : "unexpected error") << '\n';
        }
    }
    // After shutdown, submit() throws instead of queuing a job nobody runs.
    try {
        static_cast<void>(pool.submit([](std::stop_token) { return 0; }));
    } catch (const work::PoolClosed& error) {
        std::cout << "new job refused: " << error.what() << '\n';
    }
}  // Locals die in reverse order: `pool` (whose second shutdown finds
   // nothing left to do) goes before export_started, declared earlier.
// [/snippet:main]
