#include "config.hpp"

namespace app {

std::optional<Config> parse_config(const std::vector<std::string_view>& args) {
    Config config;
    for (const std::string_view arg : args) {
        if (arg == "--notify=stream") {
            config.notifier = NotifierChoice::stream;
        } else if (arg == "--notify=none") {
            config.notifier = NotifierChoice::none;
        } else {
            return std::nullopt;
        }
    }
    return config;
}

}  // namespace app
