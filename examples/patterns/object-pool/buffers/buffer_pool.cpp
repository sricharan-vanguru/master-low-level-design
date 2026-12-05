#include "buffer_pool.hpp"

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <string_view>
#include <utility>

// [snippet:pool-impl]
// Does all the allocating the pool will ever do, up front. Refuses a pool
// of no buffers or of empty buffers by throwing std::invalid_argument.
BufferPool::BufferPool(std::size_t count, std::size_t size) {
    if (count == 0 || size == 0) {
        throw std::invalid_argument{"BufferPool: count and size must be at least 1"};
    }
    buffers_.reserve(count);
    free_.reserve(count);  // so give_back never allocates
    for (std::size_t i = 0; i < count; ++i) {
        // emplace_back(size, '\0') builds a std::vector<char> of `size`
        // zero bytes directly inside buffers_.
        buffers_.emplace_back(size, '\0');
        // Indices go in backwards: for count 3, free_ becomes 2, 1, 0. The
        // back of the vector is the top of the stack, so 0 is lent first.
        free_.push_back(count - 1 - i);  // buffer 0 is lent first
    }
}

// assert stops the program with a message if the condition is false, but
// only in a debug build; with NDEBUG defined (a typical release build) it
// checks nothing. All buffers back in free_ means no lease is still alive.
BufferPool::~BufferPool() { assert(free_.size() == buffers_.size() && "a lease outlived its pool"); }

// Takes the top index off the free stack and wraps it in a Lease.
std::optional<BufferPool::Lease> BufferPool::try_acquire() {
    if (free_.empty()) {
        return std::nullopt;  // every buffer is lent out: an empty optional
    }
    const std::size_t index = free_.back();  // read the top of the stack
    free_.pop_back();                        // then remove it: no longer free
    // The pool may call Lease's private constructor because it is a friend.
    // The new Lease is moved into the returned optional.
    return Lease{*this, index};
}

// The other half of the stack: push the index back, after wiping.
void BufferPool::give_back(std::size_t index) noexcept {
    std::vector<char>& buffer = buffers_[index];
    std::fill(buffer.begin(), buffer.end(), '\0');  // the next user sees no old data
    free_.push_back(index);                         // cannot allocate: room was reserved
}
// [/snippet:pool-impl]

std::size_t BufferPool::available() const { return free_.size(); }

std::size_t BufferPool::buffer_size() const { return buffers_.front().size(); }

// [snippet:lease-impl]
// Stores where to give the buffer back (the pool's address) and which
// buffer it is. Private: only BufferPool::try_acquire calls it.
BufferPool::Lease::Lease(BufferPool& pool, std::size_t index) : pool_{&pool}, index_{index} {}

// std::exchange(other.pool_, nullptr) does two things at once: it returns
// other's pool pointer (which this lease takes) and sets other's pointer
// to nullptr. A lease with a null pool_ holds nothing, so other's
// destructor will give nothing back. index_ is just copied; without a
// pool it is never used.
BufferPool::Lease::Lease(Lease&& other) noexcept
    : pool_{std::exchange(other.pool_, nullptr)}, index_{other.index_} {}

// `a = std::move(b)`: `a` gives back the buffer it holds (if any), then
// takes the buffer of `b`, and `b` is left holding nothing.
BufferPool::Lease& BufferPool::Lease::operator=(Lease&& other) noexcept {
    // Moving a lease into itself must change nothing; without this check,
    // release() would give the buffer back and the lease would then copy
    // its own, now null, pointer and end up empty.
    if (this != &other) {
        release();  // return the old buffer first, or the pool loses it
        pool_ = std::exchange(other.pool_, nullptr);
        index_ = other.index_;
    }
    return *this;
}

// The RAII step: whenever a lease ends (end of scope, reset(), erase from
// a container), its buffer goes back.
BufferPool::Lease::~Lease() { release(); }

// Shared by the destructor and move assignment. The null check makes it
// safe on a moved-from lease, and setting pool_ to null afterwards makes
// a second call do nothing, so a buffer is never given back twice.
void BufferPool::Lease::release() noexcept {
    if (pool_ != nullptr) {
        pool_->give_back(index_);
        pool_ = nullptr;
    }
}

std::span<char> BufferPool::Lease::bytes() const {
    if (pool_ == nullptr) {
        return {};  // a moved-from lease: an empty span, not a null pointer read
    }
    // A std::vector<char> converts to a std::span<char> covering all of it.
    return pool_->buffers_[index_];
}
// [/snippet:lease-impl]

std::size_t write_message(std::span<char> out, std::string_view text) {
    if (text.size() > out.size()) {
        throw std::length_error{"write_message: the text does not fit"};
    }
    std::copy(text.begin(), text.end(), out.begin());
    return text.size();
}
