#include "log_system.hpp"

#include <stdexcept>
#include <utility>

namespace logging {

Logger::Logger(std::string name, Level level, LogSystem& system)
    : name_(std::move(name)), level_(level), system_(system) {}

// [snippet:logger-log]
void Logger::log(Level level, std::string_view message, std::vector<Field> fields) noexcept {
    if (!enabled(level)) return;  // one atomic load, then nothing
    try {
        submit(level, std::string(message), std::move(fields));
    } catch (...) {
        note_failure();
    }
}

void Logger::submit(Level level, std::string message, std::vector<Field> fields) {
    const Record record{level, name_, std::move(message), system_.now(), std::move(fields)};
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
void LogSystem::dispatch(const Record& record) noexcept {
    for (const Route& route : routes_) {
        if (record.level < route.min) continue;
        try {
            route.sink->write(record);
        } catch (...) {
            note_failure();  // the other sinks still get the record
        }
    }
}
// [/snippet:dispatch]

// [snippet:get-logger]
Logger& LogSystem::logger(std::string_view name) {
    const std::lock_guard lock(loggers_mutex_);
    auto found = loggers_.find(name);
    if (found == loggers_.end()) {
        found = loggers_.try_emplace(std::string(name), std::string(name), default_level_, *this)
                    .first;
    }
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
