#include "request_stats.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

// [snippet:main]
// Four handler threads each record 1,000 requests; the main thread waits
// for all 4,000 with wait_for_requests, then reads the totals once every
// handler has been joined.
int main() {
    // Both objects live in main() and outlive every thread below, which is
    // what makes it safe for the threads to hold references to them.
    stats::RequestStats stats;
    stats::HitCounter page_views;

    // Four threads, like four request handlers, record at the same time.
    // Which thread records first changes from run to run; the totals do not.
    {
        // std::jthread is a thread that joins (waits for itself to finish)
        // when it is destroyed. emplace_back starts each thread at once.
        std::vector<std::jthread> handlers;
        for (int worker = 0; worker < 4; ++worker) {
            // The lambda is the thread's body. It captures stats and
            // page_views by reference (&: shared with main) and worker by
            // value (each thread gets its own copy of the loop number).
            handlers.emplace_back([&stats, &page_views, worker] {
                for (int i = 0; i < 1000; ++i) {
                    const bool failed = (i % 100 == 0);  // 10 in every 1000
                    // Workers 0 and 2 use "/orders", workers 1 and 3 "/search".
                    // 250us is 250 microseconds (a std::chrono literal).
                    stats.record(worker % 2 == 0 ? "/orders" : "/search", 250us, failed);
                    page_views.record();
                }
            });
        }
        // Returns once all 4000 are recorded; a handler may still be finishing
        // its last page_views.record(), so the totals below wait for the joins.
        stats.wait_for_requests(4000);
        std::cout << "all 4000 requests recorded\n";
    }  // each std::jthread joins its thread here

    // Every thread has finished, so these reads see the final numbers.
    const stats::Snapshot now = stats.snapshot();
    std::cout << "page views: " << page_views.hits() << '\n';
    std::cout << "requests: " << now.requests << ", failures: " << now.failures << '\n';
    // Reads the copy, with no lock: `now` belongs to this thread alone.
    // [endpoint, summary] unpacks each map entry (a structured binding).
    for (const auto& [endpoint, summary] : now.endpoints) {
        // microseconds divided by a count is still microseconds: 250 here.
        const auto average = summary.total_latency / summary.requests;
        std::cout << "  " << endpoint << ": " << summary.requests << " requests, "
                  << summary.failures << " failed, average " << average.count() << " us\n";
    }
}
// [/snippet:main]
