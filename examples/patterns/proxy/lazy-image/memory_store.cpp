#include "memory_store.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

void MemoryStore::add(const std::string& name, Size size, std::uint8_t grey) {
    images_.insert_or_assign(name, Stored{size, grey});
}

std::unique_ptr<Image> MemoryStore::load(const std::string& name) {
    ++loads_;
    const auto found = images_.find(name);
    if (found == images_.end()) {
        throw std::runtime_error{"no image named " + name};
    }
    const Stored& stored = found->second;
    const auto count = static_cast<std::size_t>(stored.size.width) * static_cast<std::size_t>(stored.size.height);
    return std::make_unique<Bitmap>(name, stored.size, std::vector<std::uint8_t>(count, stored.grey));
}
