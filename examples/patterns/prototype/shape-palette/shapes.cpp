#include "shapes.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
std::string at(int x, int y) {
    return " at (" + std::to_string(x) + "," + std::to_string(y) + ")";
}
}  // namespace

// [snippet:leaves-impl]
// The member initialiser list (after the colon) sets each member before
// the body runs. std::move(colour) hands the string's contents to colour_
// instead of copying them: `colour` is this constructor's own copy and is
// not used again.
Circle::Circle(int x, int y, int radius, std::string colour)
    : x_{x}, y_{y}, radius_{radius}, colour_{std::move(colour)} {}

// The whole of Prototype for a leaf. *this is the Circle being cloned;
// std::make_unique<Circle>(*this) creates a new Circle on the heap by
// calling Circle's copy constructor with it, and returns a
// std::unique_ptr<Circle>. That converts to the declared return type,
// std::unique_ptr<Shape>, because a Circle is a Shape. The copy
// constructor is the one the compiler wrote: copying two ints, the
// radius, and a std::string is already a full, independent copy. The
// word Circle in this line is what makes the copy a Circle, which is why
// every concrete class must write its own clone().
std::unique_ptr<Shape> Circle::clone() const {
    return std::make_unique<Circle>(*this);  // the copy constructor does the work
}

void Circle::move_by(int dx, int dy) {
    x_ += dx;
    y_ += dy;
}

// For example "red circle r4 at (0,0)". at(x, y), a small helper above,
// makes the " at (x,y)" part; std::to_string turns a number into text.
std::string Circle::describe() const {
    return colour_ + " circle r" + std::to_string(radius_) + at(x_, y_);
}
// [/snippet:leaves-impl]

Label::Label(int x, int y, std::string text) : x_{x}, y_{y}, text_{std::move(text)} {}

std::unique_ptr<Shape> Label::clone() const {
    return std::make_unique<Label>(*this);
}

void Label::move_by(int dx, int dy) {
    x_ += dx;
    y_ += dy;
}

std::string Label::describe() const {
    return "label \"" + text_ + "\"" + at(x_, y_);
}

// [snippet:group-impl]
Group::Group(std::string name) : name_{std::move(name)} {}

// The deep copy. `other` is the group being copied; the new group starts
// with no children and gets its own copy of each of other's children.
//   - Shape{other} runs the base class's protected copy constructor for
//     the Shape part of this object.
//   - name_{other.name_} copies the name (a std::string copies itself).
//   - reserve(n) makes room for n children up front, so push_back below
//     does not have to grow the vector several times.
//   - Each child is known only as a Shape, so it cannot be copied with a
//     constructor call; child->clone() asks it to copy itself. If the
//     child is itself a Group, its clone() runs this same constructor
//     for its own children, so groups inside groups are copied all the
//     way down.
// `const auto& child` is a reference to each std::unique_ptr in the
// other group: it reads the pointer without copying it (a unique_ptr
// cannot be copied anyway). push_back takes the new unique_ptr returned
// by clone(), so this group owns the copy; other's children are not
// changed.
// If a clone() throws partway, the half-built group's children_ is still
// destroyed, and with it the children copied so far, so nothing leaks.
Group::Group(const Group& other) : Shape{other}, name_{other.name_} {
    children_.reserve(other.children_.size());
    for (const auto& child : other.children_) {
        children_.push_back(child->clone());
    }
}

// Refuses a null pointer, so every child can safely be used with ->
// later. std::move(child) hands ownership on to the vector: after it,
// the parameter `child` is empty and the group owns the shape.
void Group::add(std::unique_ptr<Shape> child) {
    if (!child) {
        throw std::invalid_argument{"a group cannot hold a null shape"};
    }
    children_.push_back(std::move(child));
}

// The same one line as Circle's. It calls the hand-written copy
// constructor above, which is where the deep copy happens.
std::unique_ptr<Shape> Group::clone() const {
    return std::make_unique<Group>(*this);
}

// Moving a group moves every child. `const auto&` only means the
// unique_ptr is not changed; the shape it points to can still be moved.
void Group::move_by(int dx, int dy) {
    for (const auto& child : children_) {
        child->move_by(dx, dy);
    }
}

// For example: group callout [red circle r4 at (0,0); label "Look here"
// at (8,0)]. The `?:` puts "; " before every child except the first,
// so the children are separated without a stray "; " at either end.
// Each child's own describe() runs, so nested groups print nested.
std::string Group::describe() const {
    std::string out = "group " + name_ + " [";
    for (std::size_t i = 0; i < children_.size(); ++i) {
        out += (i == 0 ? "" : "; ") + children_[i]->describe();
    }
    return out + "]";
}
// [/snippet:group-impl]
