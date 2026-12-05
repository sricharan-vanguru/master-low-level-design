#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace work {

// [snippet:types]
// The two ways to stop a pool, chosen by whoever calls shutdown().
enum class Shutdown {
    finish_queued,   // run every job already queued, then stop
    discard_queued,  // drop queued jobs and ask running ones to stop
};

// Thrown by submit() once the pool has stopped accepting jobs. It is a
// std::runtime_error (it derives from it), so code that catches that, or
// std::exception, also catches this; what() returns the message below.
struct PoolClosed : std::runtime_error {
    PoolClosed() : std::runtime_error("the pool is shut down") {}
};
// [/snippet:types]

// [snippet:pool]
// Thread safety: safe. Any thread may call submit(), including a job.
// Any thread except a worker may call shutdown(); several may call it at
// once. The destructor shuts down with Shutdown::finish_queued.
//
// Lifetime: every worker is joined before the pool's members are
// destroyed, so no job ever runs after the pool is gone. A job, and every
// object it captures, must not use anything its submitter may destroy
// once the job's future is ready: the job object itself is destroyed on
// the worker shortly after its future becomes ready. Reference captures
// are fine; captured objects whose destructors touch the submitter's
// data are not.
class WorkerPool {
public:
    // Starts `threads` worker threads, which wait for jobs at once.
    explicit WorkerPool(std::size_t threads);
    // Same as shutdown(Shutdown::finish_queued): runs every queued job,
    // then joins every worker.
    ~WorkerPool();

    // Not copyable: the pool owns its threads, and threads cannot be shared
    // between two owners. (No move is generated either.)
    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    // Queues a job that is called as job(stop_token). The future gives its
    // result or rethrows its exception. Throws PoolClosed after shutdown.
    // `Job` is any callable type, usually a lambda. The return type is
    // "a future of whatever job(stop_token) returns".
    template <typename Job>
    std::future<std::invoke_result_t<Job&, std::stop_token>> submit(Job job);

    // Stops accepting jobs, then returns when every worker has finished.
    void shutdown(Shutdown how);

    // How many jobs are waiting, not yet taken by a worker. Already out of
    // date when it returns, if other threads are submitting or working.
    [[nodiscard]] std::size_t queued() const;

private:
    // One queued job, with its type hidden: something to call with the
    // cancel token. submit() wraps each job in one of these.
    using Task = std::function<void(std::stop_token)>;

    // The loop each worker thread runs: take a job, run it, repeat, until
    // the queue is empty and shutdown has begun or worker_stop is requested.
    void run(std::stop_token worker_stop, std::stop_token cancel);

    mutable std::mutex mutex_;  // mutable: queued() is const and locks it
    // Workers sleep on it while the queue is empty. _any, because only
    // that kind can also wake on a std::stop_token.
    std::condition_variable_any work_or_shutdown_;
    std::deque<Task> queue_;  // guarded by mutex_
    bool accepting_ = true;   // guarded by mutex_
    // A std::stop_source hands out tokens (get_token()) and can later
    // request a stop that every one of those tokens sees.
    std::stop_source cancel_jobs_;  // shutdown() asks running jobs to stop
    std::mutex joining_;            // one shutdown() joins at a time

    // Declared last, so destroyed first: each std::jthread asks its
    // worker to stop and joins it while the members above still exist.
    std::vector<std::jthread> workers_;
};
// [/snippet:pool]

// [snippet:submit]
template <typename Job>
std::future<std::invoke_result_t<Job&, std::stop_token>> WorkerPool::submit(Job job) {
    // Result is the type the job returns when called with a stop token,
    // worked out by the compiler, such as std::size_t or std::string.
    using Result = std::invoke_result_t<Job&, std::stop_token>;
    // packaged_task stores the result or the exception for the future. It
    // cannot be copied, and std::function needs a copyable target, so the
    // queue holds a shared_ptr to it.
    // The job is moved into the task, which owns it from here on.
    auto task = std::make_shared<std::packaged_task<Result(std::stop_token)>>(std::move(job));
    // The caller's end of the connection; it becomes ready when the task
    // has run, or when the task is destroyed without running.
    std::future<Result> result = task->get_future();
    {
        const std::scoped_lock lock(mutex_);
        // Checked under the same lock as the push, so a shutdown cannot
        // slip in between the check and the push.
        if (!accepting_) {
            throw PoolClosed();  // the lock is released as the exception leaves
        }
        // The lambda captures `task` by value: it holds its own copy of the
        // shared_ptr, which keeps the packaged_task alive while queued.
        // Calling it runs (*task)(stop), which calls the job and stores
        // what it returned, or what it threw, for the future.
        queue_.emplace_back([task](std::stop_token stop) { (*task)(std::move(stop)); });
    }
    work_or_shutdown_.notify_one();  // one new job: wake one idle worker
    return result;
}
// [/snippet:submit]

}  // namespace work
