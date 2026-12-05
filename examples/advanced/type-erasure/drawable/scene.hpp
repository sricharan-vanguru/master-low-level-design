#pragma once

#include "canvas.hpp"
#include "drawable.hpp"
#include "drawable_ref.hpp"

#include <span>

namespace drawing {

// [snippet:scene]
// Draws any shape between two frame lines. It only uses the shape during
// the call, so it takes a view: no copy, no allocation, any shape type.
void draw_framed(DrawableRef shape, Canvas& canvas);

// The total area of shapes held by value, of any mix of types.
// std::span<const Drawable> is a view of a run of Drawables side by side,
// such as a whole std::vector<Drawable>: it reads them in place, copying
// none of them.
[[nodiscard]] double total_area(std::span<const Drawable> shapes);
// [/snippet:scene]

}  // namespace drawing
