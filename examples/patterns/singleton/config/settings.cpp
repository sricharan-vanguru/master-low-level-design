#include "settings.hpp"

#include <charconv>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {
std::string_view trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

int whole_number(std::string_view text, const std::string& where) {
    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty()) {
        throw std::invalid_argument{where + ": '" + std::string{text} + "' is not a whole number"};
    }
    return value;
}

void check_range(int value, int low, int high, std::string_view name, const std::string& where) {
    if (value < low || value > high) {
        throw std::invalid_argument{where + ": " + std::string{name} + " must be between " +
                                    std::to_string(low) + " and " + std::to_string(high)};
    }
}
}  // namespace

ShopSettings parse_settings(std::string_view text) {
    ShopSettings settings;
    int line_number = 0;
    while (!text.empty()) {
        const auto newline = text.find('\n');
        const std::string_view raw = text.substr(0, newline);
        text = newline == std::string_view::npos ? std::string_view{} : text.substr(newline + 1);
        ++line_number;

        const std::string_view line = trimmed(raw);
        if (line.empty() || line.front() == '#') {
            continue;
        }
        const std::string where = "line " + std::to_string(line_number);
        const auto equals = line.find('=');
        if (equals == std::string_view::npos) {
            throw std::invalid_argument{where + ": expected name = value"};
        }
        const std::string_view name = trimmed(line.substr(0, equals));
        const int value = whole_number(trimmed(line.substr(equals + 1)), where);
        if (name == "tax_percent") {
            check_range(value, 0, 100, name, where);
            settings.tax_percent = value;
        } else if (name == "shipping_cents") {
            check_range(value, 0, 100'000, name, where);
            settings.shipping_cents = value;
        } else if (name == "free_shipping_from_cents") {
            check_range(value, 0, 10'000'000, name, where);
            settings.free_shipping_from_cents = value;
        } else {
            throw std::invalid_argument{where + ": unknown setting '" + std::string{name} + "'"};
        }
    }
    return settings;
}
