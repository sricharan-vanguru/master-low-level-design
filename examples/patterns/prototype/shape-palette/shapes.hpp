#pragma once

#include <memory>
#include <string>
#include <vector>

#include "shape.hpp"

// [snippet:leaves]
// A filled circle with its centre at (x, y). One of the "leaf" shapes:
// it holds plain values (numbers and a string) and no other shapes.
// `final` means no class can derive from Circle, so no subclass can
// inherit Circle's clone() and be copied as a plain Circle by mistake.
// `override` on each function asks the compiler to check that it really
// replaces a virtual function of Shape.
class Circle final : public Shape {
public:
    // The colour string is taken by value and moved into the member.
    Circle(int x, int y, int radius, std::string colour);

    // A new Circle with the same position, radius, and colour.
    std::unique_ptr<Shape> clone() const override;
    void move_by(int dx, int dy) override;
    std::string describe() const override;

private:
    int x_;
    int y_;
    int radius_;
    std::string colour_;
};

// A piece of text at (x, y): the other leaf shape, built the same way.
class Label final : public Shape {
public:
    Label(int x, int y, std::string text);

    std::unique_ptr<Shape> clone() const override;
    void move_by(int dx, int dy) override;
    std::string describe() const override;

private:
    int x_;
    int y_;
    std::string text_;
};
// [/snippet:leaves]

// [snippet:group]
// Shapes that move together. A group owns its children, so copying a
// group must copy every child: a deep copy.
// Group is itself a Shape, so a group can hold other groups, and the
// palette can store a group as a preset like any other shape.
class Group final : public Shape {
public:
    // A new group with a name and no children. `explicit` stops a plain
    // string from turning into a Group by accident.
    explicit Group(std::string name);
    // The copy constructor is written by hand. The compiler's version
    // would copy children_ element by element, and a std::unique_ptr
    // cannot be copied, so copying a group would not compile. This one
    // copies the name and clones each child instead.
    Group(const Group& other);  // clones each child

    // Takes ownership of `child`: the caller hands it over with std::move
    // or passes a fresh std::make_unique result, and the group deletes it
    // when the group is destroyed.
    void add(std::unique_ptr<Shape> child);  // throws std::invalid_argument for null
    std::size_t size() const { return children_.size(); }

    std::unique_ptr<Shape> clone() const override;
    void move_by(int dx, int dy) override;
    std::string describe() const override;

private:
    std::string name_;
    // The children, in the order they were added. Each unique_ptr owns
    // one child; the vector owns the unique_ptrs. So destroying a group
    // destroys all its children, and their children, automatically.
    std::vector<std::unique_ptr<Shape>> children_;
};
// [/snippet:group]
