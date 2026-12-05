#pragma once

#include <stdexcept>
#include <string_view>
#include <vector>

// Small text helpers shared by every version. Every returned view points
// into the text passed in, so that text must outlive the views.

// A record that cannot be read.
class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string_view trim(std::string_view text);
std::vector<std::string_view> split(std::string_view text, char separator);
// Groups of non-blank lines, separated by one or more blank lines.
std::vector<std::string_view> split_blocks(std::string_view text);
// Throws ParseError unless text is a whole positive number.
int parse_id(std::string_view text);
