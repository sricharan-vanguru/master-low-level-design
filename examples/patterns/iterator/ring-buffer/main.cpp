#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

#include "before.hpp"
#include "ring_buffer.hpp"
#include "stats.hpp"

int main() {
    const std::vector<double> temperatures{18.5, 19.0, 21.5, 22.0, 20.5, 19.5};

    // [snippet:before-usage]
    // Six readings into room for four: the last two pushes overwrite the
    // first two, so the buffer has wrapped round once.
    before::Readings old_readings{4};
    for (double t : temperatures) {
        old_readings.push(t);
    }

    std::cout << "before, in storage order:";
    // Storage order: slots 0, 1, 2, 3 hold 20.5 19.5 21.5 22, because
    // 20.5 and 19.5 overwrote the two oldest readings in slots 0 and 1.
    for (double t : old_readings.storage()) {  // wrong once the buffer has wrapped
        std::cout << ' ' << t;
    }
    std::cout << "\nbefore, with the index arithmetic:";
    // Reading order: the i-th oldest reading is i slots after oldest()
    // (here 2), wrapping past the last slot with % capacity(). Slots 2, 3,
    // 0, 1 give 21.5 22 20.5 19.5. Every caller would have to write this.
    for (std::size_t i = 0; i < old_readings.size(); ++i) {
        std::cout << ' ' << old_readings.storage()[(old_readings.oldest() + i) % old_readings.capacity()];
    }
    std::cout << '\n';
    // [/snippet:before-usage]

    // [snippet:usage]
    // The same six readings into a RingBuffer of four doubles.
    RingBuffer<double> readings{4};
    for (double t : temperatures) {
        readings.push(t);
    }

    std::cout << "oldest to newest:";
    // Range-for asks readings for begin() and end() and walks between
    // them; the iterator does the wrap-around, so no arithmetic here.
    for (double t : readings) {
        std::cout << ' ' << t;
    }
    std::cout << '\n';

    // One generic average(), used on the buffer and on a plain vector.
    std::cout << "average: " << average(readings) << " (all six: " << average(temperatures) << ")\n";
    // Standard algorithms take the whole range. max_element and find_if
    // return an iterator, so `*` reads the value it points at. count_if
    // counts the values for which the lambda (a small unnamed function)
    // returns true. Both are safe to read here: the buffer is not empty,
    // and 21.5 is below 22, so find_if does find a value.
    std::cout << "highest: " << *std::ranges::max_element(readings) << '\n';
    std::cout << "above 20: " << std::ranges::count_if(readings, [](double t) { return t > 20.0; }) << '\n';
    const auto first_cool = std::ranges::find_if(readings, [](double t) { return t < 22.0; });
    std::cout << "first below 22: " << *first_cool << '\n';
    // [/snippet:usage]

    // [snippet:invalidation]
    // An iterator at the oldest value, 21.5. `auto` here is
    // RingBuffer<double>::const_iterator.
    auto oldest = readings.begin();
    std::cout << "oldest before a push: " << *oldest << '\n';
    readings.push(23.0);  // invalidates `oldest`
    // Using `oldest` here would break the rule push() documents. With this
    // implementation it would not crash: it would quietly read 22, the new
    // oldest value. Ask again instead:
    std::cout << "oldest after a push: " << *readings.begin() << '\n';
    // [/snippet:invalidation]
}
