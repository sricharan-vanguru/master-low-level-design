#pragma once

#include "canvas.hpp"

#include <concepts>

namespace drawing {

class DrawableRef;

// [snippet:concept]
// What every wrapper needs from a type: the two operations, called on a
// const object. Nothing about a base class.
// A C++20 concept is a named yes-or-no test on a type, checked by the
// compiler. The `requires (...) { ... }` part lists expressions that must
// compile for a type T: given a `const T& shape` and a `Canvas& canvas`,
// `shape.draw(canvas)` must be valid, and `shape.area()` must be valid
// and give something that converts to double. So Circle passes, and int
// fails (an int has no draw). Nothing is run; only the code is checked.
template <typename T>
concept ShapeLike = requires(const T& shape, Canvas& canvas) {
    shape.draw(canvas);
    { shape.area() } -> std::convertible_to<double>;
};

// The owning wrappers also copy what they hold. They refuse a DrawableRef:
// owning a view would hide the fact that the viewed shape can die first.
// The three parts, joined with && (all must hold): T is shape-like, T can
// be copied, and T is not DrawableRef.
template <typename T>
concept StorableShape = ShapeLike<T> && std::copy_constructible<T> && !std::same_as<T, DrawableRef>;
// [/snippet:concept]

}  // namespace drawing
