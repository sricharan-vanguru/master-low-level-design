#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "glyph.hpp"

// [snippet:document]
// One character on the page: the shared glyph, and what is particular
// to this place (the extrinsic state).
// A PlacedGlyph is small: one pointer, two ints, and a colour, and no mask.
// Many PlacedGlyphs can point at the same Glyph.
struct PlacedGlyph {
    // A pointer that only looks, never owns: deleting a PlacedGlyph does not
    // delete the glyph. `const Glyph*` means the glyph cannot be changed
    // through this pointer. It stays valid while the cache lives, because
    // the cache never moves or removes a glyph.
    const Glyph* glyph;  // observer: owned by the cache
    int x;  // where this character starts across the line
    int y;  // where its line is down the page
    Colour colour;  // this place's colour; highlighting changes only this
};

// The client of the flyweights: it keeps each character's place and asks the
// cache for the shared shape. It owns its PlacedGlyphs, but not the glyphs
// they point at, and not the cache.
class Document {
public:
    // Stores the cache's address (`&cache`), so every line this document
    // lays out uses that one cache.
    explicit Document(GlyphCache& cache) : cache_{&cache} {}

    // Lays out `text` as a new line below the previous one. If `text` is
    // not empty and the style's font is empty or its size is outside 1..128,
    // the cache throws std::invalid_argument on the first character, and
    // the document is left unchanged.
    void add_line(std::string_view text, const Style& style);
    // Recolours one place on the page; the shared glyph is not touched.
    void highlight(std::size_t line, std::size_t column, Colour colour);  // throws std::out_of_range

    const PlacedGlyph& at(std::size_t line, std::size_t column) const;  // throws std::out_of_range
    std::size_t characters() const;  // how many characters, over all lines

private:
    // Stored as a pointer, not a reference: a reference member would stop
    // one Document being assigned to another. It is never null, because the
    // constructor takes a reference.
    GlyphCache* cache_;  // borrowed: must outlive the document
    // Lines top to bottom; each inner vector is one line, left to right.
    std::vector<std::vector<PlacedGlyph>> lines_;
    int next_y_ = 0;  // the y position the next line will get
};
// [/snippet:document]
