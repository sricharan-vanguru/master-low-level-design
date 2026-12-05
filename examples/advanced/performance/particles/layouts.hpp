#pragma once

#include "particle.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace particles {

// Three ways to store the same particles. Each has the same operations,
// so the tests can check that they give the same results:
//   reserve(n)   make room for n particles
//   add(p)       append a particle
//   update(dt)   move and age every particle by dt seconds, then remove
//                the dead, keeping the order of the living
//   size()       how many are alive
//   particle(i)  a copy of the i-th; i must be less than size()

// [snippet:array-of-structs]
// Array of structs: one vector, each particle's fields side by side.
// The default choice: one allocation, contiguous, and simple.
class ArrayOfStructs {
public:
    void reserve(std::size_t n) { particles_.reserve(n); }  // one allocation for n
    void add(const Particle& p) { particles_.push_back(p); }  // copies p into the vector
    void update(float dt);

    [[nodiscard]] std::size_t size() const noexcept { return particles_.size(); }
    // Returns a copy, so the caller cannot change a particle in place.
    // [i] does not check the index, which is why i must be below size().
    [[nodiscard]] Particle particle(std::size_t i) const { return particles_[i]; }
    // A read-only view of every particle, without copying any. A span is a
    // pointer and a length; it is valid only until the vector next changes.
    [[nodiscard]] std::span<const Particle> all() const noexcept { return particles_; }

private:
    std::vector<Particle> particles_;
};
// [/snippet:array-of-structs]

// [snippet:struct-of-arrays]
// Struct of arrays: one vector per field. A loop that reads only
// positions, velocities, and lives reads only those vectors.
//
// Invariant: every column has the same length, and index i in each one
// belongs to the same particle. That rule is why this is a class with
// private columns and not a struct of public vectors.
class StructOfArrays {
public:
    void reserve(std::size_t n);
    void add(const Particle& p);
    void update(float dt);

    // Any column would do: the invariant says they all have this length.
    [[nodiscard]] std::size_t size() const noexcept { return x_.size(); }
    // Builds a Particle from entry i of every column.
    [[nodiscard]] Particle particle(std::size_t i) const;

private:
    // Calls f on every column. Adding a field means adding it here, in
    // add, and in particle.
    // F is any callable taking a column. The columns have two different
    // types, vector<float> and vector<std::uint32_t>, so the callers pass
    // generic lambdas, `[](auto& column) { ... }`, which work for both.
    // Writing the list once keeps every "do this to all columns" step from
    // forgetting one.
    template <typename F>
    void for_each_column(F f) {
        f(x_);
        f(y_);
        f(vx_);
        f(vy_);
        f(life_);
        f(size_);
        f(colour_);
        f(emitter_);
    }

    std::vector<float> x_, y_, vx_, vy_, life_;  // read by update
    std::vector<float> size_;                    // not read by update
    std::vector<std::uint32_t> colour_, emitter_;
};
// [/snippet:struct-of-arrays]

// [snippet:pointer-per-particle]
// One heap allocation per particle, reached through a vector of
// pointers. This is what a class hierarchy of particle types pushes
// you towards (std::vector<std::unique_ptr<Base>>). It is here to be
// measured against the other two, not as a recommendation.
class PointerPerParticle {
public:
    // Reserves room for n pointers only; each particle is still allocated
    // on its own when it is added.
    void reserve(std::size_t n) { particles_.reserve(n); }
    // make_unique copies p into a new heap object: one allocation per add.
    void add(const Particle& p) { particles_.push_back(std::make_unique<Particle>(p)); }
    void update(float dt);

    [[nodiscard]] std::size_t size() const noexcept { return particles_.size(); }
    // The * follows the pointer; the Particle is then copied out.
    [[nodiscard]] Particle particle(std::size_t i) const { return *particles_[i]; }

private:
    // The vector holds only pointers, side by side; the particles they own
    // are wherever the heap put them, not necessarily near each other.
    std::vector<std::unique_ptr<Particle>> particles_;
};
// [/snippet:pointer-per-particle]

}  // namespace particles
