// [snippet:bench]
// Times 100 frames of update for each layout. Not a test: the numbers
// depend on the machine, the compiler, the build type, and what else is
// running. Build with -DCMAKE_BUILD_TYPE=Release before reading them;
// a Debug build measures the debug checks, not the layout.
//
// Usage: adv_particles_bench [particles] [runs]
#include "layouts.hpp"
#include "particle.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace particles;

namespace {

constexpr int frames = 100;
constexpr float frame = 1.0f / 1024;  // short, so nothing dies

// Builds a layout of n particles. Returned by value: the vectors inside
// are moved out (or the copy is skipped entirely), not copied.
template <typename Layout>
Layout make(std::size_t n) {
    Layout layout;
    layout.reserve(n);
    for (std::size_t i = 0; i < n; ++i) layout.add(sample_particle(i));
    return layout;
}

// The sum of every x, printed so that the compiler cannot drop the
// updates as unused.
template <typename Layout>
double checksum(const Layout& layout) {
    double sum = 0;
    for (std::size_t i = 0; i < layout.size(); ++i) sum += layout.particle(i).x;
    return sum;
}

// The median time of `runs` runs. Each run starts from fresh particles
// built outside the timed part, so only update is measured.
// The median is used, not the average, because one slow run (another
// program woke up, say) would pull an average up but barely moves the
// middle value.
template <typename Layout>
void time_layout(const std::string& name, std::size_t n, int runs) {
    std::vector<double> microseconds;
    double sum = 0;
    for (int r = 0; r < runs; ++r) {
        Layout layout = make<Layout>(n);  // not timed
        // steady_clock never jumps, so stop - start is a true interval.
        const auto start = std::chrono::steady_clock::now();
        for (int f = 0; f < frames; ++f) layout.update(frame);
        const auto stop = std::chrono::steady_clock::now();
        // duration<double, std::micro> is a duration counted in
        // microseconds as a double, so fractions are kept.
        microseconds.push_back(std::chrono::duration<double, std::micro>(stop - start).count());
        sum += checksum(layout);  // after `stop`, so it is not timed either
    }
    // Sorted, the middle element is the median.
    std::sort(microseconds.begin(), microseconds.end());
    // With an even number of runs this is the upper of the two middle values.
    std::cout << name << ": median " << microseconds[microseconds.size() / 2] << " us for "
              << frames << " frames (checksum " << std::setprecision(17) << sum
              << std::setprecision(6) << ")\n";
}

}  // namespace

// argc is how many words were on the command line, including the program
// name; argv[1] and argv[2] are the optional arguments, as text.
int main(int argc, char** argv) {
    // strtoul and atoi turn text into numbers. Text with no number at its
    // start, such as "abc", gives 0, which the check below refuses.
    const std::size_t n = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 100'000;
    const int runs = argc > 2 ? std::atoi(argv[2]) : 11;
    if (n == 0 || runs <= 0) {
        std::cerr << "usage: adv_particles_bench [particles] [runs]\n";
        return 2;
    }
    std::cout << n << " particles, " << runs << " runs each\n";
    // The <...> names the layout to time; each call builds and times that class.
    time_layout<ArrayOfStructs>("array of structs", n, runs);
    time_layout<StructOfArrays>("struct of arrays", n, runs);
    time_layout<PointerPerParticle>("one allocation per particle", n, runs);
}
// [/snippet:bench]
