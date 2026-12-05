#include "saved_versions.hpp"

#include <stdexcept>
#include <utility>

SavedVersions::SavedVersions(std::size_t limit) : limit_{limit} {
    if (limit == 0) {
        throw std::invalid_argument{"SavedVersions: limit must be at least 1"};
    }
}

void SavedVersions::add(std::string text) {
    if (versions_.size() == limit_) {
        versions_.pop_front();
    }
    versions_.push_back(std::move(text));
}

const std::string& SavedVersions::latest() const {
    if (versions_.empty()) {
        throw std::out_of_range{"SavedVersions::latest: nothing saved yet"};
    }
    return versions_.back();
}
