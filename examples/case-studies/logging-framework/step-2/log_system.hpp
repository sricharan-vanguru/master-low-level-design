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
class Logger {
public:
    Logger(std::string name, Level level, LogSystem& system);
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    const std::string& name() const noexcept { return name_; }
    Level level() const noexcept { return level_.load(std::memory_order_relaxed); }
    void set_level(Level level) noexcept { level_.store(level, std::memory_order_relaxed); }
    bool enabled(Level level) const noexcept { return level >= this->level(); }

    // Logging never throws into the caller. A failure is counted by the
    // system (LogSystem::failures) and the record is lost.
    // Step 2: fields, such as log.warn("declined", {{"order", 42}}). They
    // are built by the caller before the level is checked.
    void log(Level level, std::string_view message, std::vector<Field> fields = {}) noexcept;


    // The message is built only if the level is enabled:
    //   log.debug([&] { return "cart " + cart.describe(); });
    template <std::invocable F>
    void log(Level level, F&& make_message) noexcept {
        if (!enabled(level)) return;
        try {
            submit(level, std::string(std::invoke(std::forward<F>(make_message))), {});
        } catch (...) {
            note_failure();
        }
    }

    template <typename M> void debug(M&& m) noexcept { log(Level::debug, std::forward<M>(m)); }
    template <typename M> void info(M&& m) noexcept { log(Level::info, std::forward<M>(m)); }
    template <typename M> void warn(M&& m) noexcept { log(Level::warn, std::forward<M>(m)); }
    template <typename M> void error(M&& m) noexcept { log(Level::error, std::forward<M>(m)); }

    // [snippet:logger-fields]
    // Step 2: a message with fields, as in
    //   log.warn("card declined", {{"order", 42}, {"retry", false}});
    // The brace list builds the vector in the caller, before the level is
    // checked. It is taken by value and moved on to log, so the fields are
    // not copied again. A call with two arguments goes here, because the
    // step 1 shorthands take exactly one.
    void debug(std::string_view message, std::vector<Field> fields) noexcept {
        log(Level::debug, message, std::move(fields));
    }
    void info(std::string_view message, std::vector<Field> fields) noexcept {
        log(Level::info, message, std::move(fields));
    }
    void warn(std::string_view message, std::vector<Field> fields) noexcept {
        log(Level::warn, message, std::move(fields));
    }
    void error(std::string_view message, std::vector<Field> fields) noexcept {
        log(Level::error, message, std::move(fields));
    }
    // [/snippet:logger-fields]


private:
    void submit(Level level, std::string message, std::vector<Field> fields);  // may throw
    void note_failure() noexcept;

    const std::string name_;
    std::atomic<Level> level_;  // read by every log call, changed at any time
    LogSystem& system_;
};
// [/snippet:logger]

// [snippet:log-system]
// A sink and the lowest level it wants.
struct Route {
    std::unique_ptr<Sink> sink;
    Level min = Level::debug;
};

// Owns the sinks and the loggers. main makes one and passes Logger& to
// the components that need one; there is no global instance.
class LogSystem {
public:
    // The routes are fixed here and never change, so reading them needs no
    // lock. Throws std::invalid_argument for a missing sink or clock.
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
    friend class Logger;
    Timestamp now() const { return clock_(); }
    void dispatch(const Record& record) noexcept;
    void note_failure() noexcept { failures_.fetch_add(1); }

    const std::vector<Route> routes_;
    const Clock clock_;
    const Level default_level_;
    std::mutex loggers_mutex_;
    std::map<std::string, Logger, std::less<>> loggers_;  // map nodes never move
    std::atomic<std::uint64_t> failures_{0};
};
// [/snippet:log-system]

}  // namespace logging
