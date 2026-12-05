#pragma once

#include "canvas.hpp"
#include "shape_concept.hpp"

#include <concepts>
#include <memory>
#include <type_traits>
#include <utility>

namespace drawing {

// [snippet:drawable]
// Holds any shape by value. Drawables of different shapes have one type,
// so they can share a vector, and copying a Drawable copies its shape.
// Costs: one heap allocation per shape held, and a virtual call per
// operation. A moved-from Drawable is empty: it may be assigned to,
// copied, or destroyed, but not drawn.
class Drawable {
public:
    // Implicit on purpose, like std::function: a Circle can be passed
    // wherever a Drawable is expected. The same_as test comes first, so
    // that copying a Drawable never asks whether Drawable is a shape.
    //
    // How it reads: `T&& shape` in a template is a forwarding reference.
    // It accepts anything; for a named Circle, T is `Circle&` (or
    // `const Circle&`), and for a temporary, T is `Circle`.
    // std::remove_cvref_t<T> strips the const and the & to give the plain
    // type, Circle, which is what the requires clause checks and what the
    // Model stores. std::forward<T>(shape) passes the argument on as it
    // came: a temporary is moved into the Model, a named shape is copied.
    // make_unique allocates the Model<Circle> on the heap, and self_
    // owns it from then on.
    template <typename T>
        requires(!std::same_as<std::remove_cvref_t<T>, Drawable> &&
                 StorableShape<std::remove_cvref_t<T>>)
    Drawable(T&& shape)
        : self_(std::make_unique<Model<std::remove_cvref_t<T>>>(std::forward<T>(shape))) {}

    // Copy: ask the model to clone itself, which makes a new Model holding
    // a copy of the shape. `?:` handles an empty (moved-from) source: its
    // copy is empty too, instead of calling clone through a null pointer.
    Drawable(const Drawable& other) : self_(other.self_ ? other.self_->clone() : nullptr) {}
    // Copy assignment: make the whole copy first, then swap it in.
    Drawable& operator=(const Drawable& other) {
        Drawable copy(other);  // if this throws, *this is unchanged
        // Moving a unique_ptr cannot throw. self_ takes copy's model, and
        // self_'s old model is deleted; copy is left empty.
        self_ = std::move(copy.self_);
        return *this;
    }
    // Move: the unique_ptr's own move. The model stays where it is on the
    // heap; only the pointer changes hands, and the source is left null.
    Drawable(Drawable&&) noexcept = default;
    Drawable& operator=(Drawable&&) noexcept = default;
    // Destroying self_ deletes the Model, which destroys the shape in it.
    ~Drawable() = default;

    // Each call goes through self_ to the virtual function of the Model
    // that was made for the real shape type. Not checked: calling either
    // on an empty (moved-from) Drawable dereferences a null pointer.
    void draw(Canvas& canvas) const { self_->draw(canvas); }
    [[nodiscard]] double area() const { return self_->area(); }

private:
    // The interface each stored shape is adapted to. It is private: users
    // of Drawable never see a base class or a pointer.
    // `= 0` makes each function pure virtual: Concept only says what
    // exists, and every Model must supply the code. The virtual
    // destructor makes deleting a Model through a Concept pointer run
    // Model's destructor, and so the shape's.
    struct Concept {
        virtual ~Concept() = default;
        virtual void draw(Canvas& canvas) const = 0;
        [[nodiscard]] virtual double area() const = 0;
        [[nodiscard]] virtual std::unique_ptr<Concept> clone() const = 0;
    };

    // One Model per stored type, written by the compiler from this
    // template: an Adapter from T's members to the Concept interface.
    // `final` says nothing derives from Model. For T = Circle, the compiler
    // writes a Model<Circle> whose draw calls Circle::draw, and so on.
    template <typename T>
    struct Model final : Concept {
        explicit Model(const T& s) : shape(s) {}        // copies the shape in
        explicit Model(T&& s) : shape(std::move(s)) {}  // moves a temporary in

        // `override` asks the compiler to check that each one really
        // replaces a virtual function of Concept.
        void draw(Canvas& canvas) const override { shape.draw(canvas); }
        [[nodiscard]] double area() const override { return shape.area(); }
        // Here the real type T is known, so the copy can be made: a new
        // Model<T> holding a copy of `shape`, returned as a Concept pointer.
        [[nodiscard]] std::unique_ptr<Concept> clone() const override {
            return std::make_unique<Model>(shape);
        }

        T shape;  // the shape itself, held by value inside the Model
    };

    // The only data member: owns the one Model, or is null when empty.
    std::unique_ptr<Concept> self_;
};
// [/snippet:drawable]

}  // namespace drawing
