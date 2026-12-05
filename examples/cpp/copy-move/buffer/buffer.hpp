// CPP-08 example: a buffer that owns a block of bytes and announces every
// copy and move, so you can see which one a statement performs.
//
// Ownership: Buffer owns its name and bytes by value. A copy duplicates them;
// a move transfers them and leaves the source empty.
// Thread safety: none; the trace output and the counters are shared and
// unsynchronized.
#pragma once

#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace lld::copymove {

// Totals since the last reset, so tests can check what happened.
struct Counts {
    int copies = 0;
    int moves = 0;
};
inline Counts counts;
inline bool trace = true;  // print each copy and move to std::cout

// [snippet:buffer]
// A named block of bytes that reports every copy and move. Each of the
// four copy and move operations below does the real work (duplicate or
// take over the name and bytes) and then calls note(), which adds 1 to a
// global counter (counts.copies or counts.moves, declared just above this
// class) and, if the global flag `trace` is true, prints a line such as
// "  copy-construct a" naming the object it has just filled in.
// Invariant: size() is the number of bytes owned. A moved-from Buffer is
// empty (no name, size 0); it may be assigned a new value or destroyed.
class Buffer {
public:
    // bytes_(size) makes a vector of `size` bytes, all zero ('\0'). Note the
    // round brackets: bytes_{size} would instead ask for a vector holding one
    // element, `size` squeezed into a char, which is a narrowing error.
    Buffer(std::string name, std::size_t size) : name_(std::move(name)), bytes_(size) {}

    // Copy: the new object gets its own duplicate of the bytes.
    // Copying the std::vector allocates a new block and copies every byte,
    // so afterwards changing one Buffer never affects the other.
    Buffer(const Buffer& other) : name_(other.name_), bytes_(other.bytes_) {
        note("copy-construct", counts.copies);
    }
    // Copy assignment: `*this` already exists and already owns bytes; it is
    // made into a duplicate of `other`.
    Buffer& operator=(const Buffer& other) {
        // Copy into locals first: if allocation throws, *this is unchanged.
        std::string name = other.name_;
        std::vector<char> bytes = other.bytes_;
        // Moving the locals into the members cannot throw. Each member's old
        // contents are released by its own assignment.
        name_ = std::move(name);
        bytes_ = std::move(bytes);
        note("copy-assign", counts.copies);
        // Returning a reference to this object is the convention for `=`;
        // it is what makes `x = y = z` work.
        return *this;
    }

    // Move: take over other's bytes, and leave other empty. No allocation,
    // so it cannot fail, and noexcept says so.
    // `Buffer&&` (an rvalue reference) binds only to a temporary or to an
    // object passed with std::move: one the caller lets us empty.
    // std::exchange(other.name_, {}) puts an empty value (`{}`) into
    // other.name_ and returns what it held before; that old value
    // initialises our name_. The same happens to the bytes.
    Buffer(Buffer&& other) noexcept
        : name_(std::exchange(other.name_, {})), bytes_(std::exchange(other.bytes_, {})) {
        note("move-construct", counts.moves);
    }
    // Self-move (a = std::move(a)) is harmless: exchange reads the old value
    // before it writes the new one.
    // Move assignment: our current name and bytes are released when the
    // members are assigned, and other's are taken over in their place.
    Buffer& operator=(Buffer&& other) noexcept {
        name_ = std::exchange(other.name_, {});
        bytes_ = std::exchange(other.bytes_, {});
        note("move-assign", counts.moves);
        return *this;
    }

    // Written out only to show all five; the members free themselves.
    ~Buffer() = default;

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] std::size_t size() const noexcept { return bytes_.size(); }
    // Throws std::out_of_range if index >= size().
    // vector::at checks the index (unlike []), which is where the throw
    // comes from.
    void set(std::size_t index, char value) { bytes_.at(index) = value; }
    [[nodiscard]] char get(std::size_t index) const { return bytes_.at(index); }

private:
    // `counter` is a reference (int&), so ++counter changes the global
    // counter that was passed in, not a copy of it. The function is const
    // because it does not change this Buffer, only the global totals.
    void note(const char* what, int& counter) const {
        ++counter;
        if (trace) std::cout << "  " << what << ' ' << name_ << '\n';
    }

    std::string name_;
    std::vector<char> bytes_;
};
// [/snippet:buffer]

}  // namespace lld::copymove
