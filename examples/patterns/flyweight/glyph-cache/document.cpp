#include "document.hpp"

// [snippet:document-impl]
// The same layout as the before-version, with one change: instead of making
// a mask for every character, it asks the cache for the shared glyph and
// keeps only a pointer to it, plus this place's position and colour.
void Document::add_line(std::string_view text, const Style& style) {
    std::vector<PlacedGlyph> line;  // built here first, added to lines_ at the end
    int x = 0;  // the pen starts at the left edge
    for (const char character : text) {
        // The intrinsic state comes from the cache: the first 't' in this
        // font and size makes the glyph, every later 't' gets the same one.
        // A reference (`const Glyph&`), so the glyph is not copied.
        const Glyph& glyph = cache_->get(character, style.font, style.size);
        // The extrinsic state is worked out here, by the client: the glyph's
        // address (&glyph), where it goes (x, next_y_), and its colour.
        line.push_back({&glyph, x, next_y_, style.colour});
        x += glyph.width();  // the shared glyph says how far to move the pen
    }
    // std::move hands the finished line's storage to lines_ instead of
    // copying it. The pointers inside stay valid: they point into the
    // cache, not into `line`.
    lines_.push_back(std::move(line));
    next_y_ += style.size + 4;  // the next line goes below: this size plus a 4-pixel gap
}
// [/snippet:document-impl]

void Document::highlight(std::size_t line, std::size_t column, Colour colour) {
    lines_.at(line).at(column).colour = colour;
}

const PlacedGlyph& Document::at(std::size_t line, std::size_t column) const { return lines_.at(line).at(column); }

std::size_t Document::characters() const {
    std::size_t total = 0;
    for (const auto& line : lines_) {
        total += line.size();
    }
    return total;
}
