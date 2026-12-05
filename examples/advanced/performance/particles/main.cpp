// [snippet:main]
// Fills the three layouts with the same 1000 particles, runs one second
// of frames, refills them, and runs one query, printing how many heap
// allocations each step made. The counts, not times, are the output, so
// it is the same on every run.
#include "counting_new.hpp"
#include "layouts.hpp"
#include "particle.hpp"
#include "query.hpp"

#include <array>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory_resource>
#include <string>

using namespace particles;

namespace {

constexpr std::size_t count = 1000;
constexpr float frame = 1.0f / 64;  // seconds

// The three helpers below are templates: `Layout` stands for whichever
// layout class is passed, and the compiler writes one copy per class.
// Each starts an AllocationCounter, does one job, and returns how many
// allocations the job made.

// reserve, then add `count` particles.
template <typename Layout>
std::size_t allocations_to_fill(Layout& layout) {
    const heap::AllocationCounter counter;
    layout.reserve(count);
    for (std::size_t i = 0; i < count; ++i) layout.add(sample_particle(i));
    return counter.count();
}

// Run `frames` frames of update.
template <typename Layout>
std::size_t allocations_to_run(Layout& layout, int frames) {
    const heap::AllocationCounter counter;
    for (int f = 0; f < frames; ++f) layout.update(frame);
    return counter.count();
}

// Add n more particles, without a reserve first.
template <typename Layout>
std::size_t allocations_to_add(Layout& layout, std::size_t n) {
    const heap::AllocationCounter counter;
    for (std::size_t i = 0; i < n; ++i) layout.add(sample_particle(i));
    return counter.count();
}

// True if two layouts, of any two types, hold equal particles in the same
// order. Particle's == compares every field.
template <typename A, typename B>
bool same_particles(const A& a, const B& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.particle(i) != b.particle(i)) return false;
    }
    return true;
}

// Prints one table row: the name padded to 29 characters, so the numbers
// line up, then the value. std::left and std::setw do the padding.
void row(const std::string& name, std::size_t value) {
    std::cout << "  " << std::left << std::setw(29) << name << value << '\n';
}

}  // namespace

int main() {
    ArrayOfStructs aos;
    StructOfArrays soa;
    PointerPerParticle pointers;

    std::cout << count << " particles in three layouts\n";
    std::cout << "allocations to add them, after one reserve:\n";
    row("array of structs:", allocations_to_fill(aos));
    row("struct of arrays:", allocations_to_fill(soa));
    row("one allocation per particle:", allocations_to_fill(pointers));

    std::cout << "allocations during 64 frames (1 s):\n";
    row("array of structs:", allocations_to_run(aos, 64));
    row("struct of arrays:", allocations_to_run(soa, 64));
    row("one allocation per particle:", allocations_to_run(pointers, 64));

    const bool agree = same_particles(aos, soa) && same_particles(aos, pointers);
    std::cout << "alive after 1 s: " << aos.size() << ", same in every layout: "
              << (agree ? "yes" : "no") << '\n';

    // Top the layouts back up to 1000. The vectors kept their capacity when
    // particles died, so this tests whether refilling allocates again.
    const std::size_t refill = count - aos.size();
    std::cout << "allocations to add " << refill << " new particles:\n";
    row("array of structs:", allocations_to_add(aos, refill));
    row("struct of arrays:", allocations_to_add(soa, refill));
    row("one allocation per particle:", allocations_to_add(pointers, refill));

    // A query whose list lives in a 4 KiB buffer on the stack.
    // The arena hands out pieces of `buffer` in order and frees nothing
    // until it is destroyed. It must be declared after `buffer` (so it is
    // destroyed first) and before `found`, which uses it.
    std::array<std::byte, 4096> buffer;
    std::pmr::monotonic_buffer_resource arena(buffer.data(), buffer.size());
    const heap::AllocationCounter counter;
    // Box{left, bottom, right, top}; &arena is the memory resource.
    const std::pmr::vector<std::size_t> found = inside(aos, Box{0, 0, 4, 2}, &arena);
    const std::size_t used = counter.count();
    std::cout << "particles in the box (0, 0) to (4, 2): " << found.size()
              << ", allocations with an arena: " << used << '\n';
}
// [/snippet:main]
