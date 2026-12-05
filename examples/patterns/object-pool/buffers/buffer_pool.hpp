#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

// [snippet:pool]
// A fixed set of equal-sized buffers, lent out one at a time.
// Not thread-safe: use it from one thread, or guard it with a mutex.
// The pool owns every buffer for its whole life; borrowers get a Lease,
// which has the use of one buffer until the Lease ends.
class BufferPool {
public:
    // Declared here and defined below the pool, so the two classes can
    // refer to each other: try_acquire returns a Lease, and a Lease calls
    // back into the pool.
    class Lease;

    // Allocates `count` buffers of `size` bytes each, once, all zeroed.
    // Throws std::invalid_argument if either is 0.
    BufferPool(std::size_t count, std::size_t size);
    // No copying, and (because copying is deleted) no moving either: each
    // lease holds the pool's address, so the pool must never be copied or
    // moved to another address.
    BufferPool(const BufferPool&) = delete;  // leases point at the pool
    BufferPool& operator=(const BufferPool&) = delete;
    ~BufferPool();  // every lease must have ended (checked by assert)

    // A lease on a free buffer, or std::nullopt if every buffer is lent out.
    // An empty pool is a normal answer the caller must handle, which is why
    // the result is an optional and not a "null buffer". Never allocates.
    std::optional<Lease> try_acquire();

    std::size_t available() const;
    std::size_t buffer_size() const;

private:
    // Wipes the buffer and marks it free again. Private, yet Lease can call
    // it: a nested class may use the private members of the class around
    // it. noexcept, because it runs from Lease's destructor.
    void give_back(std::size_t index) noexcept;

    // Each buffer is a std::vector<char> of buffer_size() bytes. Buffers
    // are named by their index in this vector.
    std::vector<std::vector<char>> buffers_;  // never resized after construction
    // Used as a stack: the last index pushed is the next one lent out.
    std::vector<std::size_t> free_;           // indices of free buffers; room reserved for all
};

// The one owner of a lent buffer. Move-only; when it ends, it wipes the
// buffer and gives it back. This is RAII: the buffer is returned by the
// destructor, so it comes back even on an early return or an exception.
// A lease does not own memory; it holds the pool's address and the index
// of its buffer.
class BufferPool::Lease {
public:
    // Moving hands the buffer to the new lease; the old one holds nothing.
    Lease(Lease&& other) noexcept;
    Lease& operator=(Lease&& other) noexcept;  // gives back its own buffer first
    // No copies: two leases on one buffer would both give it back.
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
    ~Lease();

    // buffer_size() bytes; empty after this lease has been moved from.
    // A std::span is a view (a pointer and a length) of the buffer's bytes:
    // it borrows them, so it is valid only while this lease holds the buffer.
    std::span<char> bytes() const;

private:
    // The constructor is private, and only BufferPool is a friend, so only
    // the pool can create a lease, and only for a buffer it took off free_.
    friend class BufferPool;
    Lease(BufferPool& pool, std::size_t index);
    // Gives the buffer back if this lease still holds one; safe to call twice.
    void release() noexcept;

    BufferPool* pool_;  // null after a move
    std::size_t index_;
};
// [/snippet:pool]

// Copies text into out and returns its length.
// Throws std::length_error if text does not fit.
std::size_t write_message(std::span<char> out, std::string_view text);
