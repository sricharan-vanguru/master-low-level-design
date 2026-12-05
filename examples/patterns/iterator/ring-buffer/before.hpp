#pragma once

#include <cstddef>
#include <vector>

// [snippet:before]
namespace before {

// Keeps the last `capacity` readings. To read them in order, start at
// oldest() and wrap around the end of storage().
//
// This is the version without the Iterator pattern. Until it is full,
// push() appends; after that, each push overwrites the oldest slot and
// moves oldest() one slot on, wrapping from the last slot back to 0. So
// once the buffer has wrapped, storage order is no longer reading order,
// and every caller has to know that and do the wrap-around arithmetic.
class Readings {
public:
    // Throws std::invalid_argument if capacity is 0: a buffer that holds
    // nothing is never what the caller meant. `explicit` stops a bare
    // number from being turned into a Readings by accident.
    explicit Readings(std::size_t capacity);  // throws if 0

    void push(double value);

    // The leak in this design: callers get the raw vector, in storage
    // order, by const reference (they can read it but not change it).
    const std::vector<double>& storage() const { return storage_; }
    // The index in storage() of the oldest reading. Always 0 until the
    // buffer first fills; callers need it to read in order.
    std::size_t oldest() const { return oldest_; }
    std::size_t size() const { return storage_.size(); }
    std::size_t capacity() const { return capacity_; }

private:
    std::vector<double> storage_;  // grows to capacity_, then reused in place
    std::size_t capacity_;
    std::size_t oldest_ = 0;       // slot the next push overwrites, once full
};

}  // namespace before
// [/snippet:before]
