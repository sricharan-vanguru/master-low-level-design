#include "text.hpp"

#include <charconv>
#include <string>

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    std::size_t start = 0;
    while (true) {
        const std::size_t end = text.find(separator, start);
        if (end == std::string_view::npos) {
            parts.push_back(text.substr(start));
            return parts;
        }
        parts.push_back(text.substr(start, end - start));
        start = end + 1;
    }
}

std::vector<std::string_view> split_blocks(std::string_view text) {
    std::vector<std::string_view> blocks;
    std::size_t block_start = std::string_view::npos;
    std::size_t block_end = 0;
    std::size_t line_start = 0;
    while (line_start <= text.size()) {
        std::size_t line_end = text.find('\n', line_start);
        if (line_end == std::string_view::npos) {
            line_end = text.size();
        }
        const bool blank = trim(text.substr(line_start, line_end - line_start)).empty();
        if (!blank && block_start == std::string_view::npos) {
            block_start = line_start;
        }
        if (!blank) {
            block_end = line_end;
        }
        if (blank && block_start != std::string_view::npos) {
            blocks.push_back(text.substr(block_start, block_end - block_start));
            block_start = std::string_view::npos;
        }
        line_start = line_end + 1;
    }
    if (block_start != std::string_view::npos) {
        blocks.push_back(text.substr(block_start, block_end - block_start));
    }
    return blocks;
}

int parse_id(std::string_view text) {
    int id = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), id);
    if (error != std::errc{} || end != text.data() + text.size() || id <= 0) {
        throw ParseError{"id '" + std::string{text} + "' is not a positive number"};
    }
    return id;
}
