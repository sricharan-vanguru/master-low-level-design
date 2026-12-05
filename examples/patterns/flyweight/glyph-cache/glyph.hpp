#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

enum class Colour { black, red };

// How a run of text is drawn.
struct Style {
    std::string font;
    int size = 16;  // pixels
    Colour colour = Colour::black;
};

// A stand-in for a font library: the shape of a character, as a mask
// of size x size bytes, and how far the pen moves after it.
std::vector<std::uint8_t> rasterise(char character, const std::string& font, int size);  // throws for bad input
int advance(char character, int size);

// [snippet:glyph]
// What identifies a glyph: the same three values always give the same shape.
// Two keys are equal when all three fields are equal; ('a', "Mono", 16) and
// ('a', "Mono", 24) are different keys, so different glyphs.
struct GlyphKey {
    char character;
    std::string font;
    int size;
    // `= default` asks the compiler to write the comparisons (C++20's
    // "spaceship" operator): it compares character first, then font, then
    // size, and the first field that differs decides. std::map needs this
    // "less than" to keep its keys in order.
    auto operator<=>(const GlyphKey&) const = default;
};

// The flyweight: the shape of one character in one font and size.
// Immutable, so one glyph can be shared by every place it appears.
// Everything in it is intrinsic state: the same wherever this letter is
// drawn. Where it is drawn and in what colour live outside it, in the
// document. `final` means no class can derive from Glyph.
class Glyph final {
public:
    // Works out the width and the mask from the key, once. Throws
    // std::invalid_argument (from rasterise) for an empty font or a size
    // outside 1..128, so a Glyph that exists always has a valid mask.
    // `explicit` stops a GlyphKey from silently turning into a Glyph.
    explicit Glyph(GlyphKey key);  // rasterises; throws for bad input
    // Copying is switched off (`= delete`): a copy would be a second glyph
    // with the same key and its own mask, the very waste being avoided.
    // Because copy operations are declared, no move operations are made
    // either, so a Glyph stays where it was built.
    Glyph(const Glyph&) = delete;
    Glyph& operator=(const Glyph&) = delete;

    // Read-only access only: every function is const and there are no
    // setters, so no user of a shared glyph can change what others see.
    const GlyphKey& key() const { return key_; }
    int width() const { return width_; }
    // std::span is a read-only view of the bytes: it lets a caller look at
    // the mask without copying it. It points into this glyph, so it is only
    // valid while the glyph exists.
    std::span<const std::uint8_t> mask() const { return mask_; }

private:
    GlyphKey key_;
    int width_;  // how far the pen moves after this character
    std::vector<std::uint8_t> mask_;  // size x size bytes
};
// [/snippet:glyph]

// [snippet:cache]
// The flyweight factory: makes each glyph once, and hands out references.
// It owns every Glyph it makes; callers only borrow them. Its job is to
// make sure there is never more than one Glyph for the same key.
class GlyphCache {
public:
    GlyphCache() = default;
    // Not copyable: documents point at the glyphs inside one particular
    // cache, and a copy would hold different glyph objects for the same keys.
    GlyphCache(const GlyphCache&) = delete;
    GlyphCache& operator=(const GlyphCache&) = delete;

    // Returns the one glyph for (character, font, size), making it on the
    // first request. Later requests for the same three values return the
    // same object. Throws std::invalid_argument, and adds nothing, if the
    // glyph cannot be made (empty font, size outside 1..128).
    // Valid for as long as the cache lives.
    const Glyph& get(char character, const std::string& font, int size);

    std::size_t size() const { return glyphs_.size(); }  // how many different glyphs exist
    std::size_t mask_bytes() const;  // bytes in all the glyphs' masks, each counted once

private:
    // Sorted by GlyphKey, using the operator<=> above. Each element lives
    // in its own separately allocated node.
    std::map<GlyphKey, Glyph> glyphs_;  // a node-based map: adding never moves a glyph
};
// [/snippet:cache]
