#include "before.hpp"

#include <utility>

namespace before {

// [snippet:before-impl]
// Builds one line of characters, left to right, then adds it to the end of
// the document. The line is built in a local vector first, so if rasterise
// throws part-way, the document is left exactly as it was.
void Document::add_line(std::string_view text, const Style& style) {
    std::vector<Character> line;
    int x = 0;  // the pen starts at the left edge
    for (const char character : text) {  // one pass per character, spaces included
        const int width = advance(character, style.size);
        // The braces build a Character field by field, in the order the
        // struct declares them. Two things are paid again for every
        // character: style.font is copied into a new std::string, and
        // rasterise makes a brand-new size x size mask (256 bytes at size
        // 16), even for a letter this line has already used.
        line.push_back({character, style.font, style.size, rasterise(character, style.font, style.size), width, x,
                        next_y_, style.colour});
        x += width;  // the next character starts where this one ends
    }
    // std::move hands the finished line's storage over to lines_ instead of
    // copying every Character; `line` is not used again.
    lines_.push_back(std::move(line));
    next_y_ += style.size + 4;  // the next line goes below: this size plus a 4-pixel gap
}
// [/snippet:before-impl]

void Document::highlight(std::size_t line, std::size_t column, Colour colour) {
    lines_.at(line).at(column).colour = colour;
}

const Character& Document::at(std::size_t line, std::size_t column) const { return lines_.at(line).at(column); }

std::size_t Document::characters() const {
    std::size_t total = 0;
    for (const auto& line : lines_) {
        total += line.size();
    }
    return total;
}

std::size_t Document::mask_bytes() const {
    std::size_t total = 0;
    for (const auto& line : lines_) {
        for (const Character& character : line) {
            total += character.mask.size();
        }
    }
    return total;
}

}  // namespace before
