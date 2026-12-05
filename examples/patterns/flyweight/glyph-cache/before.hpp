#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "glyph.hpp"

namespace before {

// [snippet:before]
// Every character carries everything needed to draw it. A Character is a
// plain value: copying one copies all of it, including its own mask, and
// changing one never affects another. Nothing is shared, so nothing can go
// wrong between characters; the cost is that identical data is repeated.
struct Character {
    char character;    // which letter, digit, or space this is
    std::string font;  // the font name, repeated in every character of the line
    int size;          // the size in pixels, also repeated
    std::vector<std::uint8_t> mask;  // size x size bytes, for every character
    int width;   // how far the pen moves after this character
    int x;       // where this character starts across the line
    int y;       // where its line is down the page
    Colour colour;
};

// A document laid out the straightforward way: a list of lines, each a list
// of full Character values. It owns all of them by value.
class Document {
public:
    // Lays out `text` as a new line below the previous one, in `style`.
    // Calls the font library (rasterise) once for EVERY character, even if
    // the same letter was drawn a moment ago. If `text` is not empty and the
    // style has an empty font or a size outside 1..128, rasterise throws
    // std::invalid_argument and the document is left unchanged.
    void add_line(std::string_view text, const Style& style);
    // Changes the colour of one character only. `line` and `column` count
    // from 0.
    void highlight(std::size_t line, std::size_t column, Colour colour);  // throws std::out_of_range

    const Character& at(std::size_t line, std::size_t column) const;  // throws std::out_of_range
    std::size_t characters() const;  // how many characters, over all lines
    std::size_t mask_bytes() const;  // the bytes held in all the masks added together

private:
    // The outer vector is the lines, top to bottom; each inner vector is one
    // line's characters, left to right. lines_[2][5] is line 2, column 5.
    std::vector<std::vector<Character>> lines_;
    int next_y_ = 0;  // the y position the next line will get
};
// [/snippet:before]

}  // namespace before
