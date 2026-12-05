#include <iostream>
#include <memory>
#include <vector>

#include "palette.hpp"
#include "shapes.hpp"

int main() {
    // [snippet:usage]
    // Two presets. std::make_unique creates each shape on the heap and
    // returns the std::unique_ptr that owns it; add takes that ownership,
    // so from here on the palette owns the presets.
    Palette palette;
    palette.add("dot", std::make_unique<Circle>(0, 0, 4, "red"));
    palette.add("note", std::make_unique<Label>(0, 0, "TODO"));

    // The canvas owns the shapes placed on it. Each make() returns a new
    // clone of the preset, and push_back moves that unique_ptr into the
    // vector (it is a temporary, so no std::move is needed).
    std::vector<std::unique_ptr<Shape>> canvas;
    canvas.push_back(palette.make("dot"));
    canvas.push_back(palette.make("dot"));
    // back() is the last shape added: the second dot.
    canvas.back()->move_by(30, 0);  // moves this copy only

    // The user builds a callout from two shapes and saves it as a preset.
    auto callout = std::make_unique<Group>("callout");
    callout->add(palette.make("dot"));
    callout->add(std::make_unique<Label>(8, 0, "Look here"));
    // std::move hands the group to the palette. `callout` is a named
    // variable, so without std::move the call would try to copy it, and
    // a unique_ptr cannot be copied: it would not compile. After this
    // line `callout` is empty (null), so it must not be dereferenced.
    palette.add("callout", std::move(callout));

    // A deep copy of the saved group, moved down by 50. The preset and
    // its two children stay where they were.
    canvas.push_back(palette.make("callout"));
    canvas.back()->move_by(0, 50);

    // Print each placed shape, then each preset by name. names() is
    // sorted, so the presets print as callout, dot, note.
    for (const auto& shape : canvas) {
        std::cout << "canvas: " << shape->describe() << '\n';
    }
    for (const auto& name : palette.names()) {
        std::cout << "preset " << name << ": " << palette.preset(name).describe() << '\n';
    }
    // [/snippet:usage]
}
