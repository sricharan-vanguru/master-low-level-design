#pragma once

#include <memory>
#include <string>

// [snippet:shape]
// Anything that can be placed on the canvas: the prototype interface.
// Code that holds a Shape only through a Shape& or a
// std::unique_ptr<Shape> does not know whether it is a Circle, a Label,
// or a Group, so it cannot call the right copy constructor itself.
// Instead it asks the object to copy itself, with clone(). clone,
// move_by, and describe are "= 0" (pure virtual): Shape is abstract, so
// nobody can create a plain Shape, only a derived class that fills them
// in.
class Shape {
public:
    // Virtual, because shapes are deleted through std::unique_ptr<Shape>:
    // without it, deleting a Circle through a Shape pointer would be
    // undefined behaviour (in practice, the Circle's own members, such as
    // its colour string, would not be cleaned up).
    virtual ~Shape() = default;
    // "= delete" removes copy assignment. Through two Shape& references,
    // `*a = *b` could copy only the Shape part and leave the rest of `*a`
    // as it was (slicing), so it is not allowed at all.
    Shape& operator=(const Shape&) = delete;  // no slicing assignment through a base

    // Returns a new, independent copy of the whole object, of the same
    // concrete type, owned by the caller. A Circle returns a new Circle,
    // a Group a new Group with copies of its children. The return type is
    // std::unique_ptr<Shape> in every class: the caller owns the copy and
    // it is deleted automatically. `const`: copying does not change the
    // original.
    virtual std::unique_ptr<Shape> clone() const = 0;

    // Move the shape by dx to the right and dy down.
    virtual void move_by(int dx, int dy) = 0;
    // One line of text for the demo and the tests, such as
    // "red circle r4 at (0,0)".
    virtual std::string describe() const = 0;

protected:
    // Protected: only derived classes can use these. A derived class's
    // constructor calls Shape(), and its copy constructor calls
    // Shape(const Shape&), but no other code can construct or copy a
    // bare Shape. "= default" asks the compiler for the usual version.
    Shape() = default;
    Shape(const Shape&) = default;  // for the derived classes' copy constructors
};
// [/snippet:shape]
