#pragma once

#include <cstddef>
#include <cstdint>

namespace particles {

// [snippet:particle]
// One particle: plain data with no rule tying its fields together, so a
// struct. update reads and writes the first five fields; the last three
// are for drawing, and update's movement loop never reads them.
struct Particle {
    float x = 0, y = 0;    // position, in metres
    float vx = 0, vy = 0;  // velocity, in metres per second
    float life = 0;        // seconds left; at or below zero it is dead
    float size = 0;            // drawing only, from here down
    std::uint32_t colour = 0;  // a colour, packed into one 32-bit number
    std::uint32_t emitter = 0; // which emitter made it

    // "= default" makes == compare every field in order, so tests can
    // check that two layouts hold identical particles.
    friend bool operator==(const Particle&, const Particle&) = default;
};
// Checked when compiling, not when running: if a change to the fields, or
// a compiler that added padding, made the struct anything but 32 bytes,
// the build would stop here.
static_assert(sizeof(Particle) == 32, "eight 4-byte fields, no padding");
// [/snippet:particle]

// The i-th particle of a repeatable pattern: a grid 40 wide, speeds in
// half metres per second, and lives from 0.5 s to 1.5 s in quarter
// seconds. Every value is a sum of powers of two, so a frame of 1/64 s
// moves and ages the particles without rounding.
inline Particle sample_particle(std::size_t i) {
    const auto n = static_cast<int>(i % 100'000);
    Particle p;
    p.x = static_cast<float>(n % 40);
    p.y = static_cast<float>(n / 40);
    p.vx = 0.5f * static_cast<float>(n % 7 - 3);
    p.vy = 0.5f * static_cast<float>(n % 3 - 1);
    p.life = 0.5f + 0.25f * static_cast<float>(n % 5);
    p.size = 1.0f;
    p.colour = 0xff8000ffu;
    p.emitter = static_cast<std::uint32_t>(n % 4);
    return p;
}

}  // namespace particles
