#include "logger.hpp"

#include <ostream>
#include <utility>

void MemoryLogger::log(std::string_view message) { messages_.emplace_back(message); }

const std::vector<std::string>& MemoryLogger::messages() const { return messages_; }

StreamLogger::StreamLogger(std::ostream& out, std::string prefix) : out_{&out}, prefix_{std::move(prefix)} {}

void StreamLogger::log(std::string_view message) { *out_ << prefix_ << message << '\n'; }
