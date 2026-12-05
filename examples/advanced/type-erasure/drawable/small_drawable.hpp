#pragma once

#include "canvas.hpp"
#include "shape_concept.hpp"

#include <concepts>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace drawing {

// [snippet:small-drawable]
// Like Drawable, but a shape that is small enough, and can be moved
// without throwing, is stored inside the object itself, with no heap
// allocation. Bigger shapes go on the heap, and the buffer holds a
// pointer to them. Instead of virtual functions, each stored type gets a
// table of plain function pointers that knows which kind of storage it
// uses. (A Model<T> with virtual functions, built in the buffer, would
// also work.) A moved-from SmallDrawable is empty, as with Drawable.
class SmallDrawable {
public:
    static constexpr std::size_t buffer_size = 32;  // bytes kept inside the object

    // True if a T is stored inside the buffer, false if it goes on the heap.
    // Three conditions: it fits in 32 bytes; it needs no stricter alignment
    // than the buffer has (std::max_align_t, enough for any ordinary type);
    // and its move constructor is noexcept.
    // Moving must not throw, so that SmallDrawable's own move cannot: a
    // std::vector of them then moves elements when it grows, instead of
    // copying them.
    // It is a variable template: SmallDrawable::stores_in_place<Circle> is
    // a bool worked out by the compiler for that one type.
    template <typename T>
    static constexpr bool stores_in_place = sizeof(T) <= buffer_size &&
                                            alignof(T) <= alignof(std::max_align_t) &&
                                            std::is_nothrow_move_constructible_v<T>;

    // From any storable shape, implicitly, as for Drawable. First point ops_
    // at the table for the plain shape type (Handler<Circle>::ops, say);
    // then let that type's create build the shape in the buffer, or on the
    // heap with a pointer in the buffer. std::forward moves a temporary
    // and copies a named shape, as in Drawable.
    template <typename T>
        requires(!std::same_as<std::remove_cvref_t<T>, SmallDrawable> &&
                 StorableShape<std::remove_cvref_t<T>>)
    SmallDrawable(T&& shape) : ops_(&Handler<std::remove_cvref_t<T>>::ops) {
        Handler<std::remove_cvref_t<T>>::create(storage_, std::forward<T>(shape));
    }

    // Copy: use the same table as the source, and ask it to copy the
    // source's shape into this buffer. A null table means the source is
    // empty, and then there is nothing to copy. If the copy throws, this
    // object was never finished, so its destructor does not run.
    SmallDrawable(const SmallDrawable& other) : ops_(other.ops_) {
        if (ops_ != nullptr) ops_->copy(other.storage_, storage_);
    }
    // Copy assignment: copy first, then move the copy in, as in Drawable.
    // The `this != &other` test skips self-assignment, `a = a`.
    SmallDrawable& operator=(const SmallDrawable& other) {
        if (this != &other) {
            SmallDrawable copy(other);  // if this throws, *this is unchanged
            *this = std::move(copy);    // the move assignment below; cannot throw
        }
        return *this;
    }
    // Move: std::exchange(other.ops_, nullptr) returns other's table pointer
    // and sets other's to null in one step. Null means "empty", so other's
    // destructor will not touch the shape any more. Then the table moves
    // the shape (or just its heap pointer) from other's buffer into ours.
    SmallDrawable(SmallDrawable&& other) noexcept : ops_(std::exchange(other.ops_, nullptr)) {
        if (ops_ != nullptr) ops_->move(other.storage_, storage_);
    }
    // Move assignment: destroy our own shape first (reset), then do what
    // the move constructor does.
    SmallDrawable& operator=(SmallDrawable&& other) noexcept {
        if (this != &other) {
            reset();
            ops_ = std::exchange(other.ops_, nullptr);
            if (ops_ != nullptr) ops_->move(other.storage_, storage_);
        }
        return *this;
    }
    ~SmallDrawable() { reset(); }  // destroys the shape, if there is one

    // Every operation goes through the table. Like Drawable, these are
    // not checked: on an empty object ops_ is null.
    void draw(Canvas& canvas) const { ops_->draw(storage_, canvas); }
    [[nodiscard]] double area() const { return ops_->area(storage_); }

private:
    // What a virtual function table holds, written out: one per stored type.
    // Each member is a pointer to a function. `void (*draw)(const void*,
    // Canvas&)` reads "draw points to a function that takes a const void*
    // and a Canvas& and returns nothing". void* means "the address of
    // some bytes, type unknown": here, the buffer.
    struct Ops {
        void (*draw)(const void* storage, Canvas& canvas);
        double (*area)(const void* storage);
        void (*copy)(const void* from, void* to);     // may throw
        void (*move)(void* from, void* to) noexcept;  // leaves nothing in from to destroy
        void (*destroy)(void* storage) noexcept;
    };

    // The functions for one stored type T. In place, the buffer holds the
    // T itself; otherwise it holds a T* to a heap object.
    // Everything is static: a Handler is never created; it is a box of
    // functions for one T. `if constexpr` is decided while compiling, so
    // each Handler<T> keeps only the branch for its own kind of storage.
    template <typename T>
    struct Handler {
        // The shape, from the buffer. In place: the buffer's address is the
        // shape's address. On the heap: the buffer holds a T*, so the inner
        // * (next to std::launder) reads that pointer, and the outer * follows
        // it to the shape.
        // std::launder: see the page; it gives a usable pointer to the
        // object that placement new built at that address.
        static const T& get(const void* storage) noexcept {
            if constexpr (stores_in_place<T>) {
                return *std::launder(static_cast<const T*>(storage));
            } else {
                return **std::launder(static_cast<T* const*>(storage));
            }
        }

        // Builds a T from `shape` (copied or moved, as std::forward says).
        // `::new (storage) T(...)` is placement new: it allocates nothing,
        // and builds the object in memory we already have, the buffer.
        // On the heap path, the plain `new T(...)` allocates the shape, and
        // placement new then stores that T* in the buffer. If building the
        // shape throws, nothing has been stored.
        template <typename U>
        static void create(void* storage, U&& shape) {
            if constexpr (stores_in_place<T>) {
                ::new (storage) T(std::forward<U>(shape));
            } else {
                ::new (storage) T*(new T(std::forward<U>(shape)));
            }
        }

        static void draw(const void* storage, Canvas& canvas) { get(storage).draw(canvas); }
        static double area(const void* storage) { return get(storage).area(); }
        // A copy is a new shape made from the old one: in the other buffer,
        // or a new heap object. May throw if T's copy throws.
        static void copy(const void* from, void* to) { create(to, get(from)); }

        // In place: build a new T in `to` from the old one, then end the old
        // one's life by calling its destructor, `source.~T()`, by hand. The
        // bytes of `from` are then just bytes again. Cannot throw, because
        // only types with a noexcept move are stored in place.
        static void move(void* from, void* to) noexcept {
            if constexpr (stores_in_place<T>) {
                T& source = *std::launder(static_cast<T*>(from));
                ::new (to) T(std::move(source));
                source.~T();
            } else {
                // Only the pointer moves; the shape stays where it is.
                ::new (to) T*(*std::launder(static_cast<T**>(from)));
            }
        }

        // In place: run the destructor by hand (the buffer itself is part
        // of the SmallDrawable and is not freed). On the heap: delete the
        // shape the stored pointer points to.
        static void destroy(void* storage) noexcept {
            if constexpr (stores_in_place<T>) {
                std::launder(static_cast<T*>(storage))->~T();
            } else {
                delete *std::launder(static_cast<T**>(storage));
            }
        }

        // The table for T, filled in by the compiler: one per type, shared
        // by every SmallDrawable that holds a T.
        static constexpr Ops ops{&draw, &area, &copy, &move, &destroy};
    };

    // Destroys the shape, if any, and marks this object empty.
    void reset() noexcept {
        if (ops_ != nullptr) {
            ops_->destroy(storage_);
            ops_ = nullptr;
        }
    }

    const Ops* ops_ = nullptr;  // null when empty
    // 32 raw bytes inside the object: they hold a shape or a T*. alignas
    // puts the array on an address that suits any ordinary type.
    alignas(std::max_align_t) std::byte storage_[buffer_size];
};
// [/snippet:small-drawable]

}  // namespace drawing
