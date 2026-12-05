#pragma once

#include <string_view>

namespace logging {

// Severity, lowest first, so that levels compare with < and >=.
enum class Level { debug, info, warning, error };

[[nodiscard]] constexpr std::string_view name(Level level) noexcept {
    switch (level) {
        case Level::debug: return "debug";
        case Level::info: return "info";
        case Level::warning: return "warning";
        case Level::error: return "error";
    }
    return "unknown";
}

}  // namespace logging
