#pragma once

#include "canvas.hpp"
#include "shape_concept.hpp"

#include <concepts>
#include <memory>
#include <type_traits>

namespace drawing {

// [snippet:drawable-ref]
// Refers to any shape without owning or copying it, as std::string_view
// refers to text: a pointer to the object and a pointer per operation.
// Making one never allocates. The shape must outlive the DrawableRef, so
// use it for parameters, not for members that outlive the call.
class DrawableRef {
public:
    // From any shape-like object, implicitly. T is the shape's own type
    // (`const T&` takes no ownership and makes no copy). The same_as test
    // leaves copying a DrawableRef to the ordinary copy constructor, which
    // copies the three pointers.
    // The constructor stores:
    // - object_: the shape's address. std::addressof is & that cannot be
    //   fooled by a type that overloads operator&. Stored as a const void*,
    //   the type is forgotten here.
    // - draw_ and area_: one small function each. A lambda with nothing in
    //   its [] (no captures) can be turned into a plain function pointer.
    //   Each lambda is written inside this template, so it still knows T,
    //   and static_cast<const T*> turns the void* back into a T pointer.
    template <typename T>
        requires(!std::same_as<T, DrawableRef> && ShapeLike<T>)
    DrawableRef(const T& shape) noexcept
        : object_(std::addressof(shape)),
          draw_([](const void* object, Canvas& canvas) {
              static_cast<const T*>(object)->draw(canvas);
          }),
          area_([](const void* object) -> double { return static_cast<const T*>(object)->area(); }) {}

    // Call the stored function, handing it the stored address.
    void draw(Canvas& canvas) const { draw_(object_, canvas); }
    [[nodiscard]] double area() const { return area_(object_); }

private:
    // Not owned: nothing is freed when the view goes away.
    const void* object_;
    void (*draw_)(const void* object, Canvas& canvas);
    double (*area_)(const void* object);
};
// [/snippet:drawable-ref]

}  // namespace drawing
