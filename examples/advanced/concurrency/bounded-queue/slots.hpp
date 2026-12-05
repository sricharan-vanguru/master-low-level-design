#pragma once

#include <cstddef>
#include <optional>
#include <semaphore>
#include <stdexcept>
#include <utility>

namespace flow {

// [snippet:slots]
// A fixed number of permits for a scarce resource, such as connections to
// a slow service. Thread safety: safe. A Permit gives its slot back when
// it is destroyed, on every path, including an exception.
class Slots {
public:
    // Throws std::invalid_argument unless 1 <= count <= the semaphore's max().
    // checked(count) runs in the member initializer list, before the
    // semaphore is built, so a bad count never reaches it.
    explicit Slots(std::ptrdiff_t count) : free_(checked(count)) {}

    // Proof that its owner holds one slot. Only Slots can make one (the
    // constructor that takes a Slots& is private). Destroying it gives the
    // slot back. [[nodiscard]] on the class: the compiler warns if a
    // returned Permit is thrown away at once.
    class [[nodiscard]] Permit {
    public:
        // Moving hands the slot to the new Permit. std::exchange returns
        // other.slots_ and sets it to nullptr in one expression, so the
        // moved-from Permit owns nothing and its destructor releases nothing.
        Permit(Permit&& other) noexcept : slots_(std::exchange(other.slots_, nullptr)) {}
        // No copies: one slot, one owner. Assignment is ruled out too, so a
        // Permit always keeps the slot it was made with.
        Permit(const Permit&) = delete;
        Permit& operator=(const Permit&) = delete;
        Permit& operator=(Permit&&) = delete;
        // Gives the slot back on every path out of the owner's scope,
        // including an exception. release() adds one free permit and wakes
        // a thread waiting in acquire(), if there is one.
        ~Permit() {
            if (slots_ != nullptr) {  // nullptr: moved from, owns nothing
                slots_->free_.release();
            }
        }

    private:
        friend class Slots;  // lets Slots call the private constructor
        explicit Permit(Slots& slots) noexcept : slots_(&slots) {}
        Slots* slots_;  // not owned: the Slots must outlive every Permit
    };

    // Waits until a slot is free.
    // free_.acquire() takes one permit from the semaphore, sleeping while
    // none is free. Only then is the Permit made, so a Permit always
    // stands for a slot really taken. Making it cannot throw (noexcept).
    [[nodiscard]] Permit acquire() {
        free_.acquire();
        return Permit(*this);
    }

    // Returns std::nullopt at once if every slot is taken. It may also,
    // rarely, return std::nullopt when a slot is free, as the standard
    // allows: treat std::nullopt as "not now".
    [[nodiscard]] std::optional<Permit> try_acquire() {
        if (!free_.try_acquire()) {  // never waits
            return std::nullopt;
        }
        return Permit(*this);  // moved into the returned optional
    }

private:
    // Returns `count` unchanged if the semaphore can accept it; otherwise
    // throws, because building std::counting_semaphore with a count above
    // max() is undefined behavior. (A count of 0 is allowed by the
    // semaphore, but Slots with no slots could never be used.)
    static std::ptrdiff_t checked(std::ptrdiff_t count) {
        if (count < 1 || count > std::counting_semaphore<>::max()) {
            throw std::invalid_argument("Slots needs a count from 1 to the semaphore's maximum");
        }
        return count;
    }

    // The count of free slots. <> takes the default for the largest count
    // it must support.
    std::counting_semaphore<> free_;
};
// [/snippet:slots]

}  // namespace flow
