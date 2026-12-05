#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "before.hpp"
#include "document.hpp"
#include "glyph.hpp"
#include "lld_test.hpp"

namespace {
const Style body{"Mono", 16, Colour::black};
}

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records a
// failure, and prints both values, if they are not equal. They come from the
// site's small test header, lld_test.hpp. `body` is Mono at size 16.
// The test: four identical letters still make four masks of 16 x 16 bytes
// each, because nothing is shared.
LLD_TEST(before_every_character_holds_its_own_mask) {
    before::Document doc;
    doc.add_line("aaaa", body);
    LLD_CHECK_EQ(doc.characters(), std::size_t{4});
    LLD_CHECK_EQ(doc.mask_bytes(), std::size_t{4 * 16 * 16});
}
// [/snippet:before-tests]

// [snippet:tests]
// static_assert is checked by the compiler, not when the tests run: if a
// Glyph or a GlyphCache could be copied, this file would not compile.
// std::is_copy_constructible_v<T> is true when a T can be made by copying
// another T; the `!` in front demands that it is false.
static_assert(!std::is_copy_constructible_v<Glyph> && !std::is_copy_assignable_v<Glyph>);
static_assert(!std::is_copy_constructible_v<GlyphCache>);

// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) does the same when
// the two differ, and prints both; LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp. `body` is Mono at size 16.

// Five 'a's over two lines, all Mono 16: one glyph is made, both lines point
// at that same object, and only one 16 x 16 mask exists.
LLD_TEST(the_same_character_font_and_size_share_one_glyph) {
    GlyphCache cache;
    Document doc{cache};
    doc.add_line("aaaa", body);
    doc.add_line("a", body);
    LLD_CHECK_EQ(cache.size(), std::size_t{1});
    // Equal pointers mean the very same glyph, not just a similar one.
    LLD_CHECK(doc.at(0, 0).glyph == doc.at(1, 0).glyph);
    LLD_CHECK_EQ(cache.mask_bytes(), std::size_t{16 * 16});
}

// The key is all three values: changing only the size, or only the font,
// gives a separate glyph. &small is the address of the glyph `small` refers
// to, so the check compares objects, not their contents.
LLD_TEST(a_different_font_or_size_is_a_different_glyph) {
    GlyphCache cache;
    const Glyph& small = cache.get('a', "Mono", 16);
    const Glyph& large = cache.get('a', "Mono", 24);
    const Glyph& serif = cache.get('a', "Serif", 16);
    LLD_CHECK(&small != &large && &small != &serif);
    LLD_CHECK_EQ(cache.size(), std::size_t{3});
}

// Two 't's share one glyph, yet highlighting the second leaves the first
// black, and each has its own x: the second starts after the first's width,
// 16 / 2 = 8 pixels.
LLD_TEST(position_and_colour_belong_to_each_place) {
    GlyphCache cache;
    Document doc{cache};
    doc.add_line("tt", body);
    doc.highlight(0, 1, Colour::red);
    LLD_CHECK(doc.at(0, 0).glyph == doc.at(0, 1).glyph);
    LLD_CHECK(doc.at(0, 0).colour == Colour::black);
    LLD_CHECK(doc.at(0, 1).colour == Colour::red);
    LLD_CHECK_EQ(doc.at(0, 0).x, 0);
    LLD_CHECK_EQ(doc.at(0, 1).x, 8);
}

// Take a reference to one glyph, then add 128 more ('b' at every size from
// 1 to 128). If the cache moved glyphs as it grew, `first` would now dangle.
// The check proves that asking again gives the same address, and that the
// old reference still reads the right glyph.
LLD_TEST(glyphs_stay_where_they_are_as_the_cache_grows) {
    GlyphCache cache;
    const Glyph& first = cache.get('a', "Mono", 16);
    for (int size = 1; size <= 128; ++size) {
        cache.get('b', "Mono", size);
    }
    LLD_CHECK(&cache.get('a', "Mono", 16) == &first);
    LLD_CHECK_EQ(first.key().character, 'a');
}

// An empty font and a size of 0 are both refused by rasterise, and a failed
// request leaves nothing behind in the cache: its size is still 0.
LLD_TEST(a_glyph_that_cannot_be_made_is_not_cached) {
    GlyphCache cache;
    LLD_CHECK_THROWS(cache.get('a', "", 16), std::invalid_argument);
    LLD_CHECK_THROWS(cache.get('a', "Mono", 0), std::invalid_argument);
    LLD_CHECK_EQ(cache.size(), std::size_t{0});
}

// One line of two characters: column 2 does not exist, and neither does
// line 1. Both throw std::out_of_range, from the vectors' .at().
LLD_TEST(a_place_outside_the_document_is_refused) {
    GlyphCache cache;
    Document doc{cache};
    doc.add_line("ab", body);
    LLD_CHECK_THROWS(doc.at(0, 2), std::out_of_range);
    LLD_CHECK_THROWS(doc.highlight(1, 0, Colour::red), std::out_of_range);
}
// [/snippet:tests]
