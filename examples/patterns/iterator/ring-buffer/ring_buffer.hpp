#pragma once

#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

// [snippet:ring-buffer]
// Keeps the last `capacity` values pushed; when full, a push replaces
// the oldest. Iteration goes from the oldest value to the newest.
//
// It is a class template: `T` is the type of value stored, chosen by the
// user, so RingBuffer<double> holds doubles and RingBuffer<std::string>
// holds strings. The layout (which slot holds which value) stays private;
// callers see only begin() and end(), and the iterator they return walks
// the values in the order they were pushed.
template <typename T>
class RingBuffer {
public:
    // Declares the nested iterator class now, so begin() and end() below
    // can name it. Its full definition comes after RingBuffer.
    class const_iterator;

    // Reserves room for `capacity` values up front, so later pushes never
    // allocate. Throws std::invalid_argument if capacity is 0: there would
    // be no slot to put a value in, and `% capacity_` would divide by 0.
    explicit RingBuffer(std::size_t capacity) : capacity_{capacity} {
        if (capacity == 0) {
            throw std::invalid_argument("a ring buffer needs a capacity of at least 1");
        }
        storage_.reserve(capacity);
    }

    // Invalidates every iterator into this buffer.
    //
    // Two cases. While the buffer is not yet full, the value is appended,
    // and oldest_ stays 0. Once it is full, the value overwrites the oldest
    // one, in slot oldest_, and oldest_ moves one slot on; `% capacity_`
    // makes it wrap from the last slot back to 0. `value` is taken by value
    // and then moved into the slot (std::move), so a std::string, say, is
    // not copied a second time.
    void push(T value) {
        if (storage_.size() < capacity_) {
            storage_.push_back(std::move(value));
            return;  // still filling up: nothing is overwritten
        }
        storage_[oldest_] = std::move(value);  // the new value replaces the oldest
        oldest_ = (oldest_ + 1) % capacity_;   // the next slot now holds the oldest
    }

    std::size_t size() const { return storage_.size(); }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return storage_.empty(); }

    // begin() is position 0 (the oldest value); end() is position size(),
    // one past the newest, which is never read. `this` is a pointer to
    // this buffer, so the iterator knows which buffer to read from. Both
    // are const: they only hand out read-only iterators.
    const_iterator begin() const { return const_iterator{this, 0}; }
    const_iterator end() const { return const_iterator{this, size()}; }

private:
    // The value `position` places after the oldest one.
    // This is the only place that knows the layout. The oldest value sits
    // in slot oldest_, the next in oldest_ + 1, and so on, wrapping past
    // the last slot back to 0, which is what `% capacity_` does. Before the
    // buffer is full, oldest_ is 0 and position is simply the slot.
    const T& at_position(std::size_t position) const { return storage_[(oldest_ + position) % capacity_]; }

    std::vector<T> storage_;   // grows to capacity_, then is reused in place
    std::size_t capacity_;
    std::size_t oldest_ = 0;   // where the oldest value is, once full
};
// [/snippet:ring-buffer]

// [snippet:iterator]
// The iterator: a small object that remembers which buffer it reads and
// how far along it is, counted from the oldest value. `*it` reads the
// value there, `++it` moves one value on, and `it == other` asks whether
// two iterators are at the same place. That is all range-for and the
// standard algorithms need. It never changes the buffer (hence const_).
// `RingBuffer<T>::const_iterator` names the class declared inside
// RingBuffer above; `template <typename T>` is repeated because it
// belongs to the template.
template <typename T>
class RingBuffer<T>::const_iterator {
public:
    // Five type names the standard library looks up to learn what this
    // iterator is: its category (forward: it only moves forwards, and a
    // copy can walk over the same values again), the type of value it
    // visits, the signed type for the distance between two iterators,
    // and what operator-> and operator* return.
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = const T*;
    using reference = const T&;

    // Forward iterators must be default-constructible. Such an iterator
    // points at no buffer (buffer_ is nullptr) and must not be read.
    const_iterator() = default;

    // Read the value at this position: the buffer does the wrap-around.
    // It returns a const reference, so nothing is copied.
    reference operator*() const { return buffer_->at_position(position_); }
    // it->member: `**this` calls operator* above to get the value, and
    // `&` takes its address. Lets callers write it->size() for strings.
    pointer operator->() const { return &**this; }

    // Pre-increment, ++it: move on one value and return this iterator.
    // A plain + 1, because positions count from the oldest, not slots.
    const_iterator& operator++() {
        ++position_;
        return *this;
    }
    // Post-increment, it++: the unused `int` parameter is how C++ tells
    // this form apart from ++it. It keeps a copy of where the iterator
    // was, moves on with ++*this (the function above), and returns the
    // copy, so `auto before = it++;` gets the old position.
    const_iterator operator++(int) {
        const_iterator before = *this;
        ++*this;
        return before;
    }

    // `= default` compares the members one by one: equal only if both
    // iterators read the same buffer and are at the same position. This
    // is how a loop knows it has reached end().
    bool operator==(const const_iterator&) const = default;

private:
    // Only RingBuffer may call the private constructor below, so only
    // begin() and end() can make an iterator that points into a buffer.
    friend class RingBuffer;
    const_iterator(const RingBuffer* buffer, std::size_t position) : buffer_{buffer}, position_{position} {}

    const RingBuffer* buffer_ = nullptr;  // observes; the buffer must outlive the iterator
    std::size_t position_ = 0;            // 0 is the oldest value; size() is the end
};
// [/snippet:iterator]
