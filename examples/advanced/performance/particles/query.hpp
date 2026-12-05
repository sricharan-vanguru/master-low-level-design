#pragma once

#include "layouts.hpp"

#include <cstddef>
#include <memory_resource>
#include <vector>

namespace particles {

struct Box {
    float left = 0, bottom = 0, right = 0, top = 0;  // edges included
};

// [snippet:query]
// The indexes of the particles inside box, in order. The caller chooses
// where the list's memory comes from: pass an arena that is reset every
// frame, and a query that fits in it never calls the global operator new.
// std::pmr::vector is an ordinary vector whose allocator asks a
// std::pmr::memory_resource for memory instead of calling new directly.
// The resource is passed as a raw pointer because the function does not
// own it: the caller must keep it alive for as long as the returned
// vector exists. The edges of the box count as inside.
[[nodiscard]] std::pmr::vector<std::size_t> inside(const ArrayOfStructs& particles,
                                                   const Box& box,
                                                   std::pmr::memory_resource* memory);
// [/snippet:query]

}  // namespace particles
