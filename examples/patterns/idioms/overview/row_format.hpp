#pragma once

#include <concepts>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "cell.hpp"

// [snippet:policies]
// What every row-format policy must provide, checked at compile time.
// Read it as: Format::separator must exist and convert to a string_view,
// and Format::field(text) must compile for a string_view text and give
// something that converts to a std::string. Both are used through the
// class name, with no object, so they must be static members.
template <typename Format>
concept RowFormat = requires(std::string_view text) {
    { Format::separator } -> std::convertible_to<std::string_view>;
    { Format::field(text) } -> std::convertible_to<std::string>;
};

// A policy has no per-object data and no virtual functions: just a separator
// fixed at compile time (static constexpr) and a static function.
struct CsvFormat {
    static constexpr std::string_view separator = ",";
    // Quotes a field that holds a comma, a quote, or a line break, and
    // doubles any quotes inside it.
    static std::string field(std::string_view text);
};

// Plain text needs no escaping: field returns the text unchanged.
struct PlainFormat {
    static constexpr std::string_view separator = " | ";
    static std::string field(std::string_view text) { return std::string{text}; }
};
// [/snippet:policies]

// [snippet:row-writer]
// Policy-based design: the format is a template parameter, chosen when the
// code is compiled. RowWriter<CsvFormat> and RowWriter<PlainFormat> are
// different types, and neither has a virtual call.
// `template <RowFormat Format>` accepts only a type that meets the
// RowFormat concept, so RowWriter<int> is rejected where it is written.
template <RowFormat Format>
class RowWriter {
public:
    // Appends one row as one line: each cell's text, passed through the
    // policy's field, with the policy's separator between cells (not
    // before the first), then a newline.
    void add(const std::vector<Cell>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (i > 0) {
                text_ += Format::separator;
            }
            // Format::field is an ordinary call to a static function, fixed
            // when RowWriter<Format> is compiled; no virtual dispatch.
            text_ += Format::field(cells[i].text());
        }
        text_ += '\n';
    }

    // Everything added so far: a reference to the writer's own string, so
    // nothing is copied. It must not be used after the writer is destroyed.
    const std::string& text() const { return text_; }

private:
    std::string text_;
};
// [/snippet:row-writer]
