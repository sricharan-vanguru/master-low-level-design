#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "shape.hpp"

// [snippet:palette]
// Named presets. Each preset is a configured object, a prototype; making
// a shape from a preset clones it. The user can add presets while the
// program runs, so the palette cannot know their classes in advance.
class Palette final {
public:
    // Stores `preset` under `name`; the palette owns it from now on (the
    // caller passes it with std::move or straight from std::make_unique).
    // Throws std::invalid_argument for an empty name, a null preset, or
    // a name already in use.
    void add(std::string name, std::unique_ptr<Shape> preset);

    // A new copy of the preset, owned by the caller. Throws
    // std::invalid_argument for an unknown name. The preset itself is not
    // changed, which is why make can be const. std::string_view is a
    // read-only view of some text, so a caller can pass "dot" without a
    // std::string being built for the call.
    std::unique_ptr<Shape> make(std::string_view name) const;

    // The stored preset itself, to look at (for example to describe it).
    // It is a reference into the palette, not a copy: it is valid only
    // while the palette and that preset exist.
    const Shape& preset(std::string_view name) const;  // throws like make
    std::vector<std::string> names() const;           // sorted

private:
    // Name to preset. The map owns each preset through its unique_ptr,
    // and keeps the names sorted. The third argument, std::less<>, is a
    // "transparent" comparison: it lets find() compare a std::string_view
    // with the stored std::string keys directly, without first making a
    // std::string from the view.
    std::map<std::string, std::unique_ptr<Shape>, std::less<>> presets_;
};
// [/snippet:palette]
