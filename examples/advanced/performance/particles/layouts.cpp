#include "layouts.hpp"

#include <algorithm>

namespace particles {

// [snippet:aos-update]
// One frame: move and age every particle, then remove the dead. dt is the
// frame's length in seconds.
void ArrayOfStructs::update(float dt) {
    // Particle& (a reference, not a copy) so the changes are made to the
    // particles in the vector itself.
    for (Particle& p : particles_) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.life -= dt;
    }
    // erase_if removes every element for which the lambda says true, and
    // keeps the others in their original order. Removing never frees the
    // vector's memory: its capacity stays the same.
    std::erase_if(particles_, [](const Particle& p) { return p.life <= 0; });
}
// [/snippet:aos-update]

void StructOfArrays::reserve(std::size_t n) {
    // A failure part way leaves some columns with more room than others,
    // but every column keeps its length, so the invariant holds.
    for_each_column([n](auto& column) { column.reserve(n); });
}

// [snippet:soa-add]
// Appends one particle: one value to the end of each of the eight
// columns. The hard part is failure. If the fifth push_back threw, four
// columns would be one longer than the rest, and the invariant would be
// broken. So all the allocating is done first, and the push_backs only
// run once none of them can throw.
void StructOfArrays::add(const Particle& p) {
    // Make room in every column first. reserve can throw, but it changes
    // no lengths, so a failure here leaves the columns in step.
    const std::size_t needed = size() + 1;
    // capacity() is how many the column can hold before it must allocate.
    // Doubling it, as push_back typically does, keeps adding cheap on average: a
    // column grows only now and then, not on every add. std::max covers an
    // empty column, whose capacity is 0.
    for_each_column([needed](auto& column) {
        if (column.capacity() < needed) {
            column.reserve(std::max(needed, 2 * column.capacity()));
        }
    });
    // Every column now has room, and copying a number cannot throw, so
    // none of these can fail part way.
    x_.push_back(p.x);
    y_.push_back(p.y);
    vx_.push_back(p.vx);
    vy_.push_back(p.vy);
    life_.push_back(p.life);
    size_.push_back(p.size);
    colour_.push_back(p.colour);
    emitter_.push_back(p.emitter);
}
// [/snippet:soa-add]

Particle StructOfArrays::particle(std::size_t i) const {
    return Particle{x_[i], y_[i], vx_[i], vy_[i], life_[i], size_[i], colour_[i], emitter_[i]};
}

// [snippet:soa-update]
// The same frame as ArrayOfStructs::update, column by column. The
// movement loop touches only x_, y_, vx_, vy_, and life_; the removal
// must then keep all eight columns in step, so it is written by hand.
void StructOfArrays::update(float dt) {
    const std::size_t n = size();
    for (std::size_t i = 0; i < n; ++i) {  // entry i of each column is particle i
        x_[i] += vx_[i] * dt;
        y_[i] += vy_[i] * dt;
        life_[i] -= dt;
    }
    // Removing the dead must move every column the same way. erase_if on
    // one column cannot do it: the test is on life, and the other columns
    // would not know which entries went. Like std::remove_if, start at the
    // first dead particle: the living before it are already in place.
    //
    // `kept` counts the survivors found so far, and is also the index where
    // the next survivor belongs. Invariant: entries 0 to kept - 1 of every
    // column hold the survivors seen so far, in their original order.
    std::size_t kept = 0;
    // Skip the living at the front: they are already where they belong.
    while (kept < n && life_[kept] > 0) ++kept;
    for (std::size_t i = kept; i < n; ++i) {
        if (life_[i] > 0) {
            // Copy survivor i down to slot `kept` in every column. kept is
            // always less than i here (at least one dead entry came before
            // i), so this only moves entries towards the front, over dead ones or
            // ones already copied.
            for_each_column([kept, i](auto& column) { column[kept] = column[i]; });
            ++kept;
        }
    }
    // Cut every column to the survivors. Shrinking with resize keeps the
    // capacity, so a later add does not need to allocate.
    for_each_column([kept](auto& column) { column.resize(kept); });
}
// [/snippet:soa-update]

void PointerPerParticle::update(float dt) {
    for (const std::unique_ptr<Particle>& p : particles_) {
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->life -= dt;
    }
    std::erase_if(particles_, [](const std::unique_ptr<Particle>& p) { return p->life <= 0; });
}

}  // namespace particles
