#include "log_system.hpp"

#include <stdexcept>
#include <utility>

namespace logging {

Logger::Logger(std::string name, Level level, LogSystem& system)
    : name_(std::move(name)), level_(level), system_(system) {}

// [snippet:logger-log]
// The plain form: the message is already text. noexcept, so nothing may
// escape: every exception inside is caught and counted, and the record is
// lost. (A string the caller builds before the call is built in the
// caller's code, outside this promise.)
void Logger::log(Level level, std::string_view message) noexcept {
    if (!enabled(level)) return;  // one atomic load, then nothing
    try {
        // The string_view only points at the caller's characters; the
        // record needs its own std::string, which may throw bad_alloc.
        submit(level, std::string(message));
    } catch (...) {
        note_failure();
    }
}

// Builds the record and hands it to the system. Shared by both forms of
// log, which catch anything it throws (from the clock, or a copy).
void Logger::submit(Level level, std::string message) {
    // Brace initialisation fills the Record's members in declaration
    // order: level, logger name (copied), message (moved in, because this
    // function owns its copy and does not need it again), time from the
    // system's clock.
    const Record record{level, name_, std::move(message), system_.now()};
    system_.dispatch(record);
}
// [/snippet:logger-log]

void Logger::note_failure() noexcept { system_.note_failure(); }

LogSystem::LogSystem(std::vector<Route> routes, Clock clock, Level default_level)
    : routes_(std::move(routes)), clock_(std::move(clock)), default_level_(default_level) {
    if (!clock_) throw std::invalid_argument("a log system needs a clock");
    for (const Route& route : routes_) {
        if (!route.sink) throw std::invalid_argument("a route needs a sink");
    }
}

LogSystem::~LogSystem() { flush(); }

// [snippet:dispatch]
// Gives the record to every sink that wants it, in the order the routes
// were given. Reads routes_ with no lock: they never change after the
// constructor. A sink that throws loses only its own line; the rest still
// get the record.
void LogSystem::dispatch(const Record& record) noexcept {
    for (const Route& route : routes_) {
        if (record.level < route.min) continue;  // below this sink's level: skip it
        try {
            route.sink->write(record);
        } catch (...) {
            note_failure();  // the other sinks still get the record
        }
    }
}
// [/snippet:dispatch]

// [snippet:get-logger]
// Find the logger with this name, or make it. The lock makes "look, then
// add" one step, so two threads asking for a new name at once get the
// same logger, not two. Throws std::bad_alloc if memory runs out.
Logger& LogSystem::logger(std::string_view name) {
    const std::lock_guard lock(loggers_mutex_);
    // `found` is an iterator: a position in the map, or end() for "none".
    auto found = loggers_.find(name);
    if (found == loggers_.end()) {
        // try_emplace(key, args...) builds the Logger in place inside the
        // map, from (name, default level, this system). That matters: a
        // Logger cannot be copied or moved. It returns a pair of (iterator,
        // inserted?); .first keeps the iterator.
        found = loggers_.try_emplace(std::string(name), std::string(name), default_level_, *this)
                    .first;
    }
    // found->second is the Logger part of the map entry (first is the
    // name). The reference stays valid while the system lives, because a
    // map never moves its elements.
    return found->second;
}
// [/snippet:get-logger]

void LogSystem::flush() noexcept {
    for (const Route& route : routes_) {
        try {
            route.sink->flush();
        } catch (...) {
            note_failure();
        }
    }
}

}  // namespace logging
