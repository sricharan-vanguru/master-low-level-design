#include "before.hpp"

#include <stdexcept>

namespace before {

Readings::Readings(std::size_t capacity) : capacity_{capacity} {
    if (capacity == 0) {
        throw std::invalid_argument("capacity must be at least 1");
    }
    storage_.reserve(capacity);
}

void Readings::push(double value) {
    if (storage_.size() < capacity_) {
        storage_.push_back(value);
        return;
    }
    storage_[oldest_] = value;
    oldest_ = (oldest_ + 1) % capacity_;
}

}  // namespace before
