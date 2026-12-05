#pragma once

#include <cstddef>
#include <string>
#include <vector>

// [snippet:document]
// An open text file: a name and its lines, without line endings.
struct Document {
    std::string name;
    std::vector<std::string> lines;
};

// The text as written to disk: every line followed by '\n'.
std::string joined(const Document& document);

// Words are runs of characters other than spaces and tabs.
std::size_t word_count(const Document& document);
// [/snippet:document]

// [snippet:edits]
// Three edits that both designs use, so that they produce the same text.

// Removes spaces and tabs at the end of the line.
void trim_trailing(std::string& line);

// Replaces each tab with spaces up to the next multiple of width.
// Throws std::invalid_argument if width is less than 1.
void expand_tabs(std::string& line, int width);

// Keeps the first of several blank lines in a row (blank: empty, or only
// spaces and tabs) and removes the rest.
void collapse_blank_lines(std::vector<std::string>& lines);
// [/snippet:edits]
