#include "layouts.hpp"
#include "particle.hpp"
#include "query.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <memory_resource>
#include <vector>

using namespace particles;

namespace {

constexpr float frame = 1.0f / 64;

template <typename Layout>
Layout filled(std::size_t n) {
    Layout layout;
    for (std::size_t i = 0; i < n; ++i) layout.add(sample_particle(i));
    return layout;
}

template <typename Layout>
std::vector<Particle> contents(const Layout& layout) {
    std::vector<Particle> all;
    for (std::size_t i = 0; i < layout.size(); ++i) all.push_back(layout.particle(i));
    return all;
}

Particle moving(float x, float vx, float life) {
    Particle p;
    p.x = x;
    p.vx = vx;
    p.life = life;
    return p;
}

}  // namespace

// [snippet:agreement-test]
// The layouts are three representations of one thing, so after the same
// frames they must hold the same particles in the same order.
//
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) does the
// same for an equality and prints both values when they differ. They
// come from the site's small test header, lld_test.hpp.
//
// filled<Layout>(n) and contents(layout) are helpers earlier in this
// file: the first adds sample particles 0 to n - 1 to a new layout, the
// second copies a layout's particles out into a std::vector<Particle>.
// Comparing two such vectors with == compares every field of every
// particle, in order.
LLD_TEST(the_three_layouts_agree_frame_by_frame) {
    ArrayOfStructs aos = filled<ArrayOfStructs>(1000);
    StructOfArrays soa = filled<StructOfArrays>(1000);
    PointerPerParticle pointers = filled<PointerPerParticle>(1000);
    // Checked after every frame, not only at the end, so a difference is
    // caught in the frame that caused it.
    for (int f = 0; f < 100; ++f) {
        aos.update(frame);
        soa.update(frame);
        pointers.update(frame);
        LLD_CHECK(contents(soa) == contents(aos));
        LLD_CHECK(contents(pointers) == contents(aos));
    }
    // 100 frames of 1/64 s is 1.5625 s, so this also proves removal ran.
    LLD_CHECK_EQ(aos.size(), std::size_t{0});  // every life is at most 1.5 s
}
// [/snippet:agreement-test]

LLD_TEST(update_moves_by_velocity_times_time) {
    StructOfArrays soa;
    soa.add(moving(1.0f, 2.0f, 1.0f));
    soa.update(0.25f);
    const Particle p = soa.particle(0);
    LLD_CHECK(p.x == 1.5f);
    LLD_CHECK(p.life == 0.75f);
}

LLD_TEST(a_particle_is_removed_when_its_life_reaches_zero) {
    StructOfArrays soa;
    soa.add(moving(0, 0, 2 * frame));
    soa.add(moving(1, 0, 3 * frame));
    soa.update(frame);
    LLD_CHECK_EQ(soa.size(), std::size_t{2});
    soa.update(frame);  // the first is now at exactly zero
    LLD_CHECK_EQ(soa.size(), std::size_t{1});
    LLD_CHECK(soa.particle(0).x == 1.0f);  // the second moved into its place
}

LLD_TEST(removal_keeps_the_order_and_every_field_of_the_living) {
    StructOfArrays soa;
    for (int i = 0; i < 6; ++i) {
        Particle p = moving(static_cast<float>(i), 0, (i % 2 == 0) ? frame : 1.0f);
        p.size = static_cast<float>(10 + i);
        p.colour = static_cast<std::uint32_t>(100 + i);
        p.emitter = static_cast<std::uint32_t>(i);
        soa.add(p);
    }
    soa.update(frame);  // removes 0, 2 and 4
    LLD_CHECK_EQ(soa.size(), std::size_t{3});
    for (std::size_t k = 0; k < 3; ++k) {
        const Particle p = soa.particle(k);
        const auto original = static_cast<int>(2 * k + 1);
        LLD_CHECK(p.x == static_cast<float>(original));
        LLD_CHECK(p.size == static_cast<float>(10 + original));
        LLD_CHECK_EQ(p.colour, static_cast<std::uint32_t>(100 + original));
        LLD_CHECK_EQ(p.emitter, static_cast<std::uint32_t>(original));
    }
}

LLD_TEST(a_query_finds_the_particles_inside_the_box_edges_included) {
    ArrayOfStructs aos;
    aos.add(moving(0, 0, 1));
    aos.add(moving(5, 0, 1));
    aos.add(moving(2, 0, 1));
    aos.add(moving(2.5f, 0, 1));
    const std::pmr::vector<std::size_t> found =
        inside(aos, Box{0, 0, 2, 0}, std::pmr::new_delete_resource());
    LLD_CHECK(found == (std::pmr::vector<std::size_t>{0, 2}));
}
