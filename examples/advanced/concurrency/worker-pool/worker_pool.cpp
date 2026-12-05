#include "worker_pool.hpp"

namespace work {

// [snippet:constructor]
// Starts the workers. This runs in the constructor body, after every
// member has been built, so no worker can see a half-made pool.
WorkerPool::WorkerPool(std::size_t threads) {
    // Room for every thread up front, so emplace_back below never has to
    // allocate: the only step in the loop that can fail is starting a thread.
    workers_.reserve(threads);
    for (std::size_t i = 0; i < threads; ++i) {
        // If starting a thread throws, the workers already started are
        // destroyed with workers_: each is asked to stop and joined.
        // The lambda is the thread's body. It captures `this`, to call
        // run(), and `cancel`, a copy of the pool's cancel token made now
        // (an init-capture). Because the body takes a std::stop_token as
        // its first parameter, std::jthread passes in its own token: the
        // one this jthread's destructor will use to ask the worker to stop.
        workers_.emplace_back([this, cancel = cancel_jobs_.get_token()](std::stop_token stop) {
            run(std::move(stop), cancel);
        });
    }
}
// [/snippet:constructor]

WorkerPool::~WorkerPool() { shutdown(Shutdown::finish_queued); }

// [snippet:run]
// One worker's whole life: take the oldest job, run it unlocked, repeat.
// Returns once the queue is empty and either the pool is shutting down or
// worker_stop has been requested. `cancel` is handed to every job it runs.
void WorkerPool::run(std::stop_token worker_stop, std::stop_token cancel) {
    for (;;) {  // loops until one of the returns below
        Task task;  // empty; filled from the queue under the lock
        {
            // unique_lock, because the wait below unlocks and relocks it.
            std::unique_lock lock(mutex_);
            // Sleeps until there is a job or the pool is shutting down, or
            // until this worker's std::jthread is asked to stop. Returns
            // false only in the last case, with the condition still false.
            const bool woken_for_work = work_or_shutdown_.wait(
                lock, worker_stop, [this] { return !queue_.empty() || !accepting_; });
            // Here mutex_ is held again. If the wait returned true, then
            // there is a job, or accepting_ is false, or both. A queue that
            // is still not empty is worked through even during a
            // finish_queued shutdown; only an empty one ends the loop.
            if (!woken_for_work || queue_.empty()) {
                return;  // asked to stop, or shut down with nothing left
            }
            // Take the job out of the queue (move, not copy), so this
            // worker alone owns it.
            task = std::move(queue_.front());
            queue_.pop_front();
        }  // mutex_ unlocked here
        // Runs the job. A job's exception does not escape here: the
        // packaged_task inside catches it and stores it in the future.
        task(cancel);  // the job runs with no lock held
    }  // `task` is destroyed here, at the end of each pass
}
// [/snippet:run]

// [snippet:shutdown]
// Stops the pool in five numbered steps (below), and returns only when
// every worker has finished. Safe to call more than once and from several
// threads at once, but never from a job: a worker cannot join itself.
void WorkerPool::shutdown(Shutdown how) {
    // Receives the dropped jobs, so they can be destroyed outside the lock.
    std::deque<Task> discarded;
    {
        const std::scoped_lock lock(mutex_);
        accepting_ = false;  // 1. no new jobs from now on
        if (how == Shutdown::discard_queued) {
            // swap exchanges the two deques' contents: `discarded` gets
            // every queued job, and queue_ is left empty. No job is copied.
            discarded.swap(queue_);  // 2a. take the queued jobs out
        }
    }
    if (how == Shutdown::discard_queued) {
        // Every job's `cancel` token now reports stop_requested() == true.
        // A job sees it only when it next checks; nothing is interrupted.
        cancel_jobs_.request_stop();  // 2b. ask running jobs to stop
    }
    // Sleeping workers recheck their condition: accepting_ is now false,
    // so each takes a remaining job or, if none is left, returns.
    work_or_shutdown_.notify_all();  // 3. wake every idle worker

    // 4. Destroy the dropped jobs now, with no lock held and before the
    // joins. Each dropped packaged_task makes its future throw
    // std::future_error (broken_promise) at once, so no caller, not even a
    // running job, waits for a job that will never run.
    discarded.clear();

    // Only one caller joins at a time. A second caller waits here, then
    // finds every worker already joined (not joinable) and skips them.
    // Held until shutdown returns.
    const std::scoped_lock lock(joining_);
    for (std::jthread& worker : workers_) {
        // joinable() is false for a thread that was already joined.
        if (worker.joinable()) {
            worker.join();  // 5. wait for each worker to run out of work and return
        }
    }
}
// [/snippet:shutdown]

std::size_t WorkerPool::queued() const {
    const std::scoped_lock lock(mutex_);
    return queue_.size();
}

}  // namespace work
