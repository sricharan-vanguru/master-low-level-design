#include "before.hpp"

#include <memory>
#include <stdexcept>

#include "shapes.hpp"

namespace before {

// [snippet:before]
// Copy a shape known only through a base reference: ask what it is.
// Returns a new copy owned by the caller, for the kinds this function
// lists (Circle and Label); throws std::logic_error for any other kind.
std::unique_ptr<Shape> copy_shape(const Shape& shape) {
    // dynamic_cast<const Circle*>(&shape) asks, while the program runs,
    // "is this Shape really a Circle?". If it is, the result points to it
    // as a Circle; if not, it is nullptr. The `if` declares `circle` and
    // tests it in one go: the branch runs only for a non-null pointer.
    // Inside, *circle is a Circle, so Circle's copy constructor can be
    // called.
    if (const auto* circle = dynamic_cast<const Circle*>(&shape)) {
        return std::make_unique<Circle>(*circle);
    }
    // The same question for Label. Each kind needs its own branch here.
    if (const auto* label = dynamic_cast<const Label*>(&shape)) {
        return std::make_unique<Label>(*label);
    }
    // Where it goes wrong: every kind not listed above ends up here.
    // Group was added later, by someone who did not know about this function.
    // The compiler cannot catch the gap; it shows up only when a program
    // tries to copy a group.
    throw std::logic_error{"copy_shape: unknown kind of shape"};
}
// [/snippet:before]

}  // namespace before
