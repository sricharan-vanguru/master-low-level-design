#pragma once

#include <concepts>
#include <memory>
#include <string>
#include <utility>

// [snippet:values]
// Three unrelated value types. None has a base class or a virtual function.
struct Money {
    int cents = 0;
};

struct Percent {
    int value = 0;
};

struct Label {
    std::string text;
};

// One free function per type turns it into text. Overloading picks the
// right one from the argument's type. Money holds whole cents, so 2499
// is shown as "24.99".
std::string to_text(Money money);          // "24.99", "-0.50"
std::string to_text(Percent percent);      // "+5%", "-10%", "0%"
std::string to_text(const Label& label);  // the text as it is
// [/snippet:values]

// [snippet:cell]
// Any copyable type with a to_text function. The to_text check comes first,
// so that checking Cell itself stops there instead of asking whether Cell is
// copyable while its copy constructor is being chosen.
// Read the requires block as: "given a `const T& value`, the expression
// to_text(value) must compile, and its result must convert to a
// std::string". `&&` then adds a second condition: `T` can be copied.
template <typename T>
concept CellValue = requires(const T& value) {
    { to_text(value) } -> std::convertible_to<std::string>;
} && std::copy_constructible<T>;

// Type erasure: holds a value of any CellValue type, by value, behind one
// non-template interface. Callers see neither a base class nor a pointer.
// How it works: Concept (below) is a private interface, Model<T> wraps a
// `T` and implements it, and Cell holds a unique_ptr<Concept> that points at
// some Model<T>. Cell's own functions just forward through that pointer.
class Cell {
public:
    // A constructor template: one constructor for each type `T` that meets
    // CellValue. It takes the value by value (copied, or moved from a
    // temporary), then moves it into a new Model<T> on the heap. This is the only place that knows `T`; after it
    // runs, the Cell holds only a pointer to the Concept interface, and `T`
    // has been "erased" from the Cell's type.
    template <CellValue T>
    Cell(T value) : self_{std::make_unique<Model<T>>(std::move(value))} {}  // implicit, like std::function

    // Copying asks the stored Model to clone itself, so the new Cell gets its
    // own copy of the value (a deep copy), not a second pointer to it.
    Cell(const Cell& other) : self_{other.self_->clone()} {}
    Cell& operator=(const Cell& other) {
        // clone() runs first. If it throws, self_ has not been touched yet.
        // If it succeeds, assigning the new unique_ptr deletes the old
        // Model. This also makes `a = a` safe: the clone is made before the
        // old value is deleted.
        self_ = other.self_->clone();  // copy first, so a throw changes nothing
        return *this;
    }
    // Moving just moves the pointer: no allocation, no copy of the value.
    // The moved-from Cell is left with a null self_.
    Cell(Cell&&) noexcept = default;
    Cell& operator=(Cell&&) noexcept = default;
    ~Cell() = default;

    // Do not call text() on, or copy from, a moved-from Cell; assign to it
    // or destroy it instead.
    // A virtual call: it runs the text() of whichever Model<T> is stored.
    std::string text() const { return self_->text(); }

private:
    struct Concept {  // the interface every stored type is adapted to
        virtual ~Concept() = default;
        virtual std::string text() const = 0;
        virtual std::unique_ptr<Concept> clone() const = 0;
    };

    // The adapter: it stores a `T` and answers the Concept functions by
    // calling the free function to_text on it. Writing Model<Money> in the
    // constructor above is what makes the compiler generate this struct
    // for Money.
    template <typename T>
    struct Model final : Concept {  // one per stored type, made by the compiler
        explicit Model(T v) : value{std::move(v)} {}
        std::string text() const override { return to_text(value); }
        // Inside Model<T>, plain `Model` means Model<T>. make_unique copies
        // `value` into a new Model of the same type, and the result converts
        // to a unique_ptr to the base, Concept.
        std::unique_ptr<Concept> clone() const override { return std::make_unique<Model>(value); }
        T value;
    };

    std::unique_ptr<Concept> self_;  // owned; never null, unless moved from
};
// [/snippet:cell]
