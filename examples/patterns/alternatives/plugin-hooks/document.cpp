#include "document.hpp"

#include <stdexcept>
#include <utility>

namespace {

bool is_space(char c) { return c == ' ' || c == '\t'; }

bool is_blank(const std::string& line) { return line.find_first_not_of(" \t") == std::string::npos; }

}  // namespace

std::string joined(const Document& document) {
    std::string text;
    for (const std::string& line : document.lines) {
        text += line;
        text += '\n';
    }
    return text;
}

std::size_t word_count(const Document& document) {
    std::size_t count = 0;
    for (const std::string& line : document.lines) {
        bool in_word = false;
        for (const char c : line) {
            if (!is_space(c) && !in_word) {
                ++count;
            }
            in_word = !is_space(c);
        }
    }
    return count;
}

void trim_trailing(std::string& line) {
    // find_last_not_of returns npos for an all-space line; npos + 1 is 0.
    line.erase(line.find_last_not_of(" \t") + 1);
}

void expand_tabs(std::string& line, int width) {
    if (width < 1) {
        throw std::invalid_argument{"expand_tabs: width must be at least 1"};
    }
    const auto step = static_cast<std::size_t>(width);
    std::string expanded;
    for (const char c : line) {
        if (c == '\t') {
            do {
                expanded += ' ';
            } while (expanded.size() % step != 0);
        } else {
            expanded += c;
        }
    }
    line = std::move(expanded);
}

void collapse_blank_lines(std::vector<std::string>& lines) {
    std::vector<std::string> kept;
    bool previous_blank = false;
    for (std::string& line : lines) {
        const bool blank = is_blank(line);
        if (!(blank && previous_blank)) {
            kept.push_back(std::move(line));
        }
        previous_blank = blank;
    }
    lines = std::move(kept);
}
