#include "bounded_queue.hpp"
#include "slots.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using flow::BoundedQueue;
using flow::PushResult;
using flow::WhenFull;

namespace {

const char* describe(PushResult result) {
    switch (result) {
        case PushResult::accepted: return "accepted";
        case PushResult::accepted_after_drop: return "accepted, oldest dropped";
        case PushResult::rejected: return "rejected";
        case PushResult::closed: return "closed";
    }
    return "?";
}

}  // namespace

// [snippet:main]
int main() {
    // Reject: a user-facing request is refused at once, so the caller can
    // answer "busy, try again" instead of making the user wait.
    // Room for two, so the third upload finds the queue full. No consumer
    // runs here, so nothing ever leaves the queue.
    BoundedQueue<std::string> uploads(2, WhenFull::reject);
    // Each name becomes its own std::string, `file`; push(file) copies it
    // into push's parameter, so `file` itself is unchanged.
    for (const std::string file : {"a.jpg", "b.jpg", "c.jpg"}) {
        std::cout << "upload " << file << ": " << describe(uploads.push(file)) << '\n';
    }

    // Drop oldest: only the latest readings matter, so old ones make room.
    // Room for three: readings 4 and 5 each push out the oldest (1, then 2).
    BoundedQueue<int> readings(3, WhenFull::drop_oldest);
    for (int reading = 1; reading <= 5; ++reading) {
        std::cout << "reading " << reading << ": " << describe(readings.push(reading)) << '\n';
    }
    // Closed first, so that pop() returns std::nullopt once the queue is
    // empty. On an open, empty queue pop() would wait forever, because no
    // other thread is left to push.
    readings.close();
    std::cout << "readings kept:";
    // The loop declares `reading` in its condition. An optional counts as
    // true when it holds a value, so the loop stops at std::nullopt, and
    // *reading is the int inside.
    while (const auto reading = readings.pop()) {
        std::cout << ' ' << *reading;
    }
    std::cout << '\n';

    // Block: every audit event must arrive, so a fast producer waits for a
    // slow consumer, and the queue never holds more than its capacity.
    BoundedQueue<int> audit(2, WhenFull::block);
    // Written only by the consumer thread, read by main() after the join.
    std::vector<int> received;
    {
        // Declared first, so destroyed (and joined) last in this block.
        std::jthread consumer([&audit, &received] {
            while (const auto event = audit.pop()) {
                std::this_thread::sleep_for(1ms);  // a slow write
                received.push_back(*event);
            }
        });
        // Declared after the consumer, so destroyed first: at the closing
        // brace it closes the queue, and only then is the consumer joined.
        const flow::CloseOnExit close_audit(audit);  // runs before the consumer is joined
        for (int event = 1; event <= 20; ++event) {
            // Waits while the queue is full. The only refusal under block is
            // `closed`, which cannot happen here: only close_audit closes it.
            static_cast<void>(audit.push(event));
        }
    }  // the queue is closed, even if a push threw; the consumer drains it and is joined
    // One producer and one consumer, so the events come out in the order
    // they went in: 1, 2, ..., 20.
    const bool in_order = std::is_sorted(received.begin(), received.end());
    std::cout << "audit events received: " << received.size()
              << (in_order ? ", in order" : ", out of order") << '\n';
    const bool bounded = audit.stats().high_water <= audit.capacity();
    std::cout << "audit queue " << (bounded ? "never held more than 2" : "grew too large") << '\n';

    // A scarce resource: six exports, at most two at once.
    flow::Slots export_slots(2);
    std::atomic<int> running{0};       // exports inside the limit right now
    std::atomic<int> most_at_once{0};  // the largest value `running` reached
    {
        std::vector<std::jthread> exports;
        for (int i = 0; i < 6; ++i) {
            // [&] captures export_slots, running, and most_at_once by
            // reference; all three outlive the threads.
            exports.emplace_back([&] {
                // Waits here while two other exports hold the slots. The
                // Permit is the slot: it is given back when it is destroyed.
                const flow::Slots::Permit permit = export_slots.acquire();
                // fetch_add returns the value before the add, so + 1 is
                // how many are running now, counting this one.
                const int now = running.fetch_add(1) + 1;
                // Raise most_at_once to `now` if `now` is larger, safely
                // while other threads may do the same. compare_exchange_weak
                // stores `now` only if most_at_once still equals `seen`;
                // otherwise it copies the current value into `seen` and
                // returns false, and the loop tries again. It may also fail
                // for no reason (that is what "weak" allows), which only
                // costs another pass. The loop stops once the store worked
                // or `now` is no longer larger. The body is empty on purpose.
                int seen = most_at_once.load();
                while (now > seen && !most_at_once.compare_exchange_weak(seen, now)) {
                }
                std::this_thread::sleep_for(5ms);  // stands in for the export
                running.fetch_sub(1);
                // Had code here thrown, a catch further out in this lambda would
                // find the permit already released by unwinding. An exception
                // that escapes the thread's function calls std::terminate instead.
            });  // the permit is released here, as the lambda's scope ends
        }
    }  // all six exports joined
    std::cout << "exports running at once: " << (most_at_once.load() <= 2 ? "never more than 2" : "too many")
              << '\n';
}
// [/snippet:main]
