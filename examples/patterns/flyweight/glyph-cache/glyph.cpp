#include "glyph.hpp"

#include <stdexcept>
#include <utility>

std::vector<std::uint8_t> rasterise(char character, const std::string& font, int size) {
    if (font.empty() || size < 1 || size > 128) {
        throw std::invalid_argument{"a glyph needs a font and a size from 1 to 128"};
    }
    const auto count = static_cast<std::size_t>(size) * static_cast<std::size_t>(size);
    // Not a real shape: every byte is the character's code, so the mask
    // has the right size and differs between characters.
    return std::vector<std::uint8_t>(count, static_cast<std::uint8_t>(character));
}

int advance(char character, int size) { return character == ' ' ? size / 4 : size / 2; }

Glyph::Glyph(GlyphKey key)
    : key_{std::move(key)},
      width_{advance(key_.character, key_.size)},
      mask_{rasterise(key_.character, key_.font, key_.size)} {}

// [snippet:cache-impl]
// Look first, make only if missing. The search and the insert each take
// time that grows with the logarithm of the number of glyphs (std::map is
// a sorted tree), which stays small: a document has a few dozen glyphs.
const Glyph& GlyphCache::get(char character, const std::string& font, int size) {
    GlyphKey key{character, font, size};  // copies `font` into the key
    // find returns an iterator: a position in the map. If the key is not
    // there, it returns glyphs_.end(), a "one past the last" position that
    // means "not found".
    const auto found = glyphs_.find(key);
    if (found != glyphs_.end()) {
        // A map element is a pair: `first` is the key, `second` the Glyph.
        // Hand back the glyph that is already there: no new work.
        return found->second;
    }
    // Made only on the first request; if rasterising throws, nothing is added.
    // try_emplace(key, key): the first `key` is the map key (copied in);
    // the second is passed to Glyph's constructor, which builds the glyph
    // directly inside the map's node, as a Glyph cannot be copied or moved
    // there. It returns a pair (position, inserted?); `.first->second` is
    // the glyph at that position.
    return glyphs_.try_emplace(key, key).first->second;
}
// [/snippet:cache-impl]

std::size_t GlyphCache::mask_bytes() const {
    std::size_t total = 0;
    for (const auto& [key, glyph] : glyphs_) {
        total += glyph.mask().size();
    }
    return total;
}
