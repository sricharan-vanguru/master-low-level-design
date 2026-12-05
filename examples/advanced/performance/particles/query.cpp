#include "query.hpp"

namespace particles {

std::pmr::vector<std::size_t> inside(const ArrayOfStructs& particles, const Box& box,
                                     std::pmr::memory_resource* memory) {
    std::pmr::vector<std::size_t> found(memory);
    const std::span<const Particle> all = particles.all();
    for (std::size_t i = 0; i < all.size(); ++i) {
        const Particle& p = all[i];
        if (p.x >= box.left && p.x <= box.right && p.y >= box.bottom && p.y <= box.top) {
            found.push_back(i);
        }
    }
    return found;
}

}  // namespace particles
