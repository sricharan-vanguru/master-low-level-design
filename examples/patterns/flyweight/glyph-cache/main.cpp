#include <iostream>
#include <string>

#include "before.hpp"
#include "document.hpp"
#include "glyph.hpp"

int main() {
    const Style body{"Mono", 16, Colour::black};
    const Style heading{"Mono", 24, Colour::black};
    const std::string text = "the cat sat on the mat";

    {
        // [snippet:before-usage]
        // 50 lines of "the cat sat on the mat" (22 characters each, spaces
        // included) in Mono 16, then "THE END" (7 characters) in Mono 24.
        before::Document doc;
        for (int i = 0; i < 50; ++i) {
            doc.add_line(text, body);
        }
        doc.add_line("THE END", heading);
        // Every character holds its own mask, so the number of masks is
        // simply the number of characters: doc.characters() is printed twice.
        std::cout << "before: " << doc.characters() << " characters, " << doc.characters() << " masks, "
                  << doc.mask_bytes() << " mask bytes\n";
        // [/snippet:before-usage]
    }

    // [snippet:usage]
    // Objects in one scope are destroyed in reverse order of declaration, so
    // the cache, declared first, is destroyed last, after the document that
    // points into it.
    GlyphCache cache;  // declared first: the document points into it
    Document doc{cache};
    // The same text as before. This time the font library is called only
    // for the first copy of each different character in each style.
    for (int i = 0; i < 50; ++i) {
        doc.add_line(text, body);
    }
    doc.add_line("THE END", heading);
    // cache.size() is how many different glyphs exist, and mask_bytes adds
    // up each glyph's mask once, however many places use it.
    std::cout << "after: " << doc.characters() << " characters, " << cache.size() << " glyphs, "
              << cache.mask_bytes() << " mask bytes\n";

    // The first 't' on line 0 and the first 't' on line 1 share a glyph,
    // but each has its own position and colour.
    doc.highlight(0, 0, Colour::red);  // line 0, column 0: the first 't'
    const PlacedGlyph& first = doc.at(0, 0);
    const PlacedGlyph& second = doc.at(1, 0);
    // Comparing the two pointers asks "is it the same object in memory?",
    // not "do the glyphs look alike?". `?:` picks "yes" or "no" to print.
    std::cout << "same glyph: " << (first.glyph == second.glyph ? "yes" : "no") << "\n";
    std::cout << "line 0: y " << first.y << ", " << (first.colour == Colour::red ? "red" : "black") << "\n";
    std::cout << "line 1: y " << second.y << ", " << (second.colour == Colour::red ? "red" : "black") << "\n";
    // Column 4 of "the cat..." is the 'c'. Inside the string, \" prints a
    // double quote instead of ending the string.
    std::cout << "'c' in \"cat\" starts at x " << doc.at(0, 4).x << "\n";
    // [/snippet:usage]
}
