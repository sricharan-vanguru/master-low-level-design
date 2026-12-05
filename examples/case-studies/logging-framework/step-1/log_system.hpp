// Loggers, and the object that owns them and the sinks.
#pragma once

#include <atomic>
#include <concepts>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "record.hpp"
#include "sinks.hpp"

namespace logging {

class LogSystem;

// [snippet:logger]
// A named source of records, such as "payments". Made and owned by a
// LogSystem; components hold a Logger& that the system outlives.
// A logger has its own level: a record below it is thrown away at once,
// before any record is built. Every member function may be called from
// several threads at once.
class Logger {
public:
    Logger(std::string name, Level level, LogSystem& system);
    // Not copyable: there is one logger per name, and components share it
    // by reference.
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    const std::string& name() const noexcept { return name_; }
    // The level is atomic, so one thread may change it while others read
    // it without a data race. memory_order_relaxed asks only for that: the
    // level is a lone setting, and no other data is published along with
    // it, so no stronger (slower) ordering is needed.
    Level level() const noexcept { return level_.load(std::memory_order_relaxed); }
    void set_level(Level level) noexcept { level_.store(level, std::memory_order_relaxed); }
    // True if a record at `level` would be kept. `this->level()` is the
    // member function; plain `level` here is the parameter.
    bool enabled(Level level) const noexcept { return level >= this->level(); }

    // Logging never throws into the caller. A failure is counted by the
    // system (LogSystem::failures) and the record is lost.
    void log(Level level, std::string_view message) noexcept;

    // The message is built only if the level is enabled:
    //   log.debug([&] { return "cart " + cart.describe(); });
    // `template <std::invocable F>` accepts any type F that can be called
    // with no arguments (a lambda, usually). A string literal is not
    // callable, so it skips this overload and uses the one above.
    // F&& with a template parameter is a forwarding reference: it binds to
    // any argument, temporary or not, without copying it.
    template <std::invocable F>
    void log(Level level, F&& make_message) noexcept {
        if (!enabled(level)) return;  // the lambda is never called
        try {
            // std::invoke calls make_message; std::forward passes it on
            // exactly as the caller gave it. Whatever it returns (a string,
            // or a literal) is turned into a std::string. The call is inside
            // the try, so an exception from the lambda is caught too.
            submit(level, std::string(std::invoke(std::forward<F>(make_message))));
        } catch (...) {  // `...` catches an exception of any type
            note_failure();
        }
    }

    // Shorthands: log.warn(m) is log(Level::warn, m). M is whatever the
    // caller passed (a string or a lambda), forwarded unchanged, so the
    // overload choice above still happens.
    template <typename M> void debug(M&& m) noexcept { log(Level::debug, std::forward<M>(m)); }
    template <typename M> void info(M&& m) noexcept { log(Level::info, std::forward<M>(m)); }
    template <typename M> void warn(M&& m) noexcept { log(Level::warn, std::forward<M>(m)); }
    template <typename M> void error(M&& m) noexcept { log(Level::error, std::forward<M>(m)); }

private:
    void submit(Level level, std::string message);  // may throw; log catches
    void note_failure() noexcept;

    const std::string name_;
    std::atomic<Level> level_;  // read by every log call, changed at any time
    LogSystem& system_;  // not owned: the system owns this logger, and outlives it
};
// [/snippet:logger]

// [snippet:log-system]
// A sink and the lowest level it wants. unique_ptr means the route owns
// the sink: when the route is destroyed, so is the sink. The pointer is
// to the Sink base class, so a route can hold any kind of sink.
struct Route {
    std::unique_ptr<Sink> sink;
    Level min = Level::debug;  // records below this level skip this sink
};

// Owns the sinks and the loggers. main makes one and passes Logger& to
// the components that need one; there is no global instance.
class LogSystem {
public:
    // The routes are fixed here and never change, so reading them needs no
    // lock. Throws std::invalid_argument for a missing sink or clock.
    // The vector is taken by value and moved in: a unique_ptr cannot be
    // copied, so the caller passes the routes with std::move or as a
    // temporary. `clock = system_now` is a default argument.
    explicit LogSystem(std::vector<Route> routes, Clock clock = system_now,
                       Level default_level = Level::info);

    // Flushes every sink; then the sinks are destroyed, and an async sink
    // writes everything it accepted before its thread stops.
    ~LogSystem();
    LogSystem(const LogSystem&) = delete;
    LogSystem& operator=(const LogSystem&) = delete;

    // The logger with this name, made on first use at the default level.
    // Thread safe. The reference stays valid for the life of the system.
    Logger& logger(std::string_view name);

    void flush() noexcept;
    std::uint64_t failures() const noexcept { return failures_.load(); }

private:
    // `friend` lets Logger call these private functions: only a logger
    // may dispatch a record or count a failure.
    friend class Logger;
    Timestamp now() const { return clock_(); }
    void dispatch(const Record& record) noexcept;
    // fetch_add(1) adds one atomically, so two threads counting at once
    // never lose a count.
    void note_failure() noexcept { failures_.fetch_add(1); }

    const std::vector<Route> routes_;
    const Clock clock_;
    const Level default_level_;
    std::mutex loggers_mutex_;
    // Name to logger. A map element never moves once added, so a Logger&
    // stays valid. std::less<> (with empty brackets) lets find look up a
    // std::string_view without first building a std::string from it.
    std::map<std::string, Logger, std::less<>> loggers_;  // map nodes never move
    std::atomic<std::uint64_t> failures_{0};
};
// [/snippet:log-system]

}  // namespace logging
