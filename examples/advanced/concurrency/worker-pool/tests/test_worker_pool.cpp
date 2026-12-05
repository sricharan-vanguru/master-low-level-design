#include "worker_pool.hpp"

#include <lld_test.hpp>

#include <atomic>
#include <chrono>
#include <future>
#include <latch>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using work::Shutdown;
using work::WorkerPool;

LLD_TEST(a_result_and_an_exception_come_back_through_futures) {
    WorkerPool pool(2);
    auto answer = pool.submit([](std::stop_token) { return 42; });
    auto failure = pool.submit([](std::stop_token) -> int { throw std::runtime_error("no"); });
    LLD_CHECK_EQ(answer.get(), 42);
    LLD_CHECK_THROWS(static_cast<void>(failure.get()), std::runtime_error);
}

// [snippet:shutdown-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two values are not equal, and prints both; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type. They come from the site's small test header, lld_test.hpp,
// and must run on the main thread.

// Queues 100 jobs on two workers, then shuts down in the finish mode.
// Proves that shutdown returns only after all 100 have run.
LLD_TEST(finish_queued_runs_every_job_already_queued) {
    std::atomic<int> ran{0};  // atomic: both workers add to it
    WorkerPool pool(2);
    for (int i = 0; i < 100; ++i) {
        // An unnamed std::stop_token parameter: the job accepts the token
        // but never checks it. static_cast<void> says the returned future
        // is ignored on purpose.
        static_cast<void>(pool.submit([&ran](std::stop_token) { ran.fetch_add(1); }));
    }
    pool.shutdown(Shutdown::finish_queued);
    LLD_CHECK_EQ(ran.load(), 100);
    LLD_CHECK_EQ(pool.queued(), 0u);
}

// One worker is kept busy by a job that runs until it is asked to stop, so
// five more jobs certainly wait in the queue. Proves that the discard mode
// stops the running job, runs none of the five, and breaks their futures.
LLD_TEST(discard_queued_stops_the_running_job_and_breaks_queued_futures) {
    // A one-time gate: wait() blocks until count_down() brings 1 to 0.
    std::latch started{1};
    std::atomic<int> queued_ran{0};
    WorkerPool pool(1);
    auto running = pool.submit([&started](std::stop_token stop) {
        started.count_down();  // "I am running", to the main thread
        // `stop` is the pool's cancel token: only a discard shutdown
        // requests it.
        while (!stop.stop_requested()) {
            std::this_thread::sleep_for(1ms);
        }
        return true;
    });
    started.wait();  // the only worker is busy, so the next jobs stay queued
    std::vector<std::future<void>> queued;
    for (int i = 0; i < 5; ++i) {
        queued.push_back(pool.submit([&queued_ran](std::stop_token) { queued_ran.fetch_add(1); }));
    }
    LLD_CHECK_EQ(pool.queued(), 5u);

    pool.shutdown(Shutdown::discard_queued);
    static_cast<void>(running.get());  // it returned, so shutdown could finish
    LLD_CHECK_EQ(queued_ran.load(), 0);
    // Each dropped job's packaged_task was destroyed without running, so
    // its future holds a std::future_error (broken_promise), which get()
    // throws.
    for (auto& future : queued) {
        LLD_CHECK_THROWS(future.get(), std::future_error);
    }
}

// A running job waits on the future of a job that is still queued, then
// the queue is discarded. Proves the running job gets a broken promise
// instead of waiting forever, so shutdown can join it and return.
LLD_TEST(a_running_job_waiting_for_a_dropped_job_is_not_left_waiting) {
    std::latch started{1};
    // A promise is the sending end of a future. This one will carry,
    // later, the future of the job that is about to be dropped.
    std::promise<std::future<int>> hand_over;
    WorkerPool pool(1);
    // The init-capture moves the receiving end into the job. `mutable`,
    // because future.get() changes the captured future.
    auto waiter = pool.submit([&started, future = hand_over.get_future()](std::stop_token) mutable {
        started.count_down();
        std::future<int> dropped = future.get();  // waits until main hands it over
        try {
            static_cast<void>(dropped.get());  // waits for a job that never runs
            return false;  // only if the dropped job somehow ran
        } catch (const std::future_error&) {
            return true;  // the dropped job's promise was broken
        }
    });
    started.wait();  // the waiter is running, so the next job stays queued
    // Queues a job (it cannot run: the only worker is busy) and passes its
    // future to the waiter.
    hand_over.set_value(pool.submit([](std::stop_token) { return 1; }));
    pool.shutdown(Shutdown::discard_queued);  // would hang if dropped jobs outlived the joins
    LLD_CHECK(waiter.get());
}

// Proves a pool that has shut down refuses new jobs with PoolClosed.
LLD_TEST(submit_after_shutdown_throws_pool_closed) {
    WorkerPool pool(1);
    pool.shutdown(Shutdown::finish_queued);
    LLD_CHECK_THROWS(static_cast<void>(pool.submit([](std::stop_token) { return 1; })),
                     work::PoolClosed);
}
// [/snippet:shutdown-tests]

// [snippet:concurrency-tests]
// Four threads submit 500 jobs each while two other threads shut the pool
// down. Checks that every submit was either accepted or refused, and that
// every accepted job ran: the finish mode loses nothing it accepted.
LLD_TEST(many_threads_submit_while_two_threads_shut_down) {
    std::atomic<int> ran{0};
    std::atomic<int> refused{0};
    std::atomic<int> accepted{0};
    {
        WorkerPool pool(3);
        // A starting gate for six threads: arrive_and_wait() counts this
        // thread in and blocks until all six have arrived, so they start
        // together.
        std::latch go{6};
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t) {
            threads.emplace_back([&] {
                go.arrive_and_wait();
                for (int i = 0; i < 500; ++i) {
                    try {
                        static_cast<void>(pool.submit([&ran](std::stop_token) { ran.fetch_add(1); }));
                        accepted.fetch_add(1);
                    } catch (const work::PoolClosed&) {  // a shutdown got there first
                        refused.fetch_add(1);
                    }
                }
            });
        }
        for (int t = 0; t < 2; ++t) {
            threads.emplace_back([&] {
                go.arrive_and_wait();
                // Two shutdowns at once: joining_ makes the second wait for
                // the first, then return.
                pool.shutdown(Shutdown::finish_queued);
            });
        }
    }  // the threads are joined first, then the pool
    // (`threads` was declared after `pool`, so it is destroyed first.)
    LLD_CHECK_EQ(accepted.load() + refused.load(), 2000);
    LLD_CHECK_EQ(ran.load(), accepted.load());  // every accepted job ran
}

// A job submits a follow-up job and returns its future, without waiting.
// Proves submit() may be called from inside a job, and the follow-up runs.
LLD_TEST(a_job_can_queue_a_follow_up_without_waiting_for_it) {
    WorkerPool pool(1);
    // `outer` is a std::future<std::future<int>>: the outer job's result is
    // the follow-up's future.
    auto outer = pool.submit([&pool](std::stop_token) {
        // With one worker, waiting here for the follow-up would wait
        // forever: the follow-up needs the worker this job is using.
        return pool.submit([](std::stop_token) { return 42; });
    });
    std::future<int> follow_up = outer.get();  // the outer job has finished
    LLD_CHECK_EQ(follow_up.get(), 42);  // the worker is free, so the follow-up runs
}
// [/snippet:concurrency-tests]

LLD_TEST(the_destructor_waits_for_queued_jobs) {
    std::atomic<int> ran{0};
    {
        WorkerPool pool(1);
        for (int i = 0; i < 10; ++i) {
            static_cast<void>(pool.submit([&ran](std::stop_token) {
                std::this_thread::sleep_for(1ms);
                ran.fetch_add(1);
            }));
        }
    }
    LLD_CHECK_EQ(ran.load(), 10);
}
