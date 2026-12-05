#pragma once

#include <cstddef>
#include <ostream>
#include <span>
#include <utility>
#include <vector>

namespace meters {

// [snippet:secret]
// A credential's bytes. The type exists to make the safe thing the easy
// one: it cannot be copied by accident, it prints as <secret>, it
// compares without stopping at the first difference, and it overwrites
// its bytes when it is destroyed.
// It owns its own copy of the bytes, in a vector, so it does not depend on
// the buffer the token arrived in staying alive.
class Secret {
public:
    // Copies the bytes the span points at into this object's own vector
    // (the vector constructor that takes a begin and an end iterator).
    // `explicit`: a span of bytes never becomes a Secret without the
    // reader seeing the word Secret. May throw std::bad_alloc.
    explicit Secret(std::span<const std::byte> bytes) : bytes_(bytes.begin(), bytes.end()) {}

    // `= delete` removes copying: writing a copy is a compile error, so the
    // bytes cannot end up in a second place by accident.
    Secret(const Secret&) = delete;
    Secret& operator=(const Secret&) = delete;
    // Moving is allowed. `= default` moves the vector, which hands over its
    // buffer: the new Secret owns the same bytes, and the old one is empty.
    Secret(Secret&& other) noexcept = default;  // takes the bytes; copies nothing
    // Move assignment: this Secret already holds bytes, and they are about
    // to be released, so wipe them first, then take the other's buffer.
    Secret& operator=(Secret&& other) noexcept {
        wipe();
        bytes_ = std::move(other.bytes_);
        return *this;
    }
    // The destructor runs whenever a Secret goes away (end of scope, or
    // the Packet holding it is destroyed), so the wipe cannot be forgotten.
    ~Secret() { wipe(); }

    [[nodiscard]] std::size_t size() const noexcept { return bytes_.size(); }

    // Takes as long for a near miss as for a total miss, for secrets of
    // one length; the length itself is not hidden.
    [[nodiscard]] bool equals(std::span<const std::byte> other) const noexcept;
    // Compares with another Secret by passing its bytes to the function above
    // (a vector converts to a span without copying).
    [[nodiscard]] bool equals(const Secret& other) const noexcept { return equals(other.bytes_); }

    // `out << secret` prints the fixed text <secret>, never the bytes. The
    // parameter has no name because the function never looks at it.
    // `friend` makes it a free function written inside the class; the
    // compiler finds it whenever a Secret is printed with <<.
    friend std::ostream& operator<<(std::ostream& out, const Secret&) { return out << "<secret>"; }

private:
    void wipe() noexcept;  // overwrites every byte with zero (secret.cpp)

    std::vector<std::byte> bytes_;
};
// [/snippet:secret]

}  // namespace meters
