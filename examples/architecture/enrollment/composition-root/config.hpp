#pragma once

#include <optional>
#include <string_view>
#include <vector>

namespace app {

// [snippet:config]
// Which notifier to build: `stream` writes each message to the output,
// `none` drops every message (a rehearsal run). A name for a choice, not an
// object, so deciding costs nothing.
enum class NotifierChoice { stream, none };

// Everything the composition root needs to know to choose adapters.
// Plain values: reading the configuration builds no objects.
struct Config {
    NotifierChoice notifier = NotifierChoice::stream;
};

// Reads the command-line arguments that follow the program name.
// Returns no value if any argument is not recognized.
// The only arguments it knows are --notify=stream and --notify=none. With
// no arguments it returns the defaults (stream), and if an option is given
// twice the last one wins. std::optional<Config> is "a Config, or nothing":
// a refusal is an empty optional, not an exception.
std::optional<Config> parse_config(const std::vector<std::string_view>& args);
// [/snippet:config]

}  // namespace app
