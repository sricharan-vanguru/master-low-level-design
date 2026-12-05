#include <iostream>

#include "hire.hpp"
#include "v1.hpp"
#include "v2.hpp"
#include "v3.hpp"

int main() {
    const Tool drill{"drill", Category::power, 1500};
    const Tool ladder{"ladder", Category::hand, 800};
    const Tool digger{"mini digger", Category::heavy, 12000};
    const Customer kim{"Kim", {{drill, 3}, {ladder, 9}, {digger, 1}}};

    // [snippet:usage]
    // kim hires a drill for 3 days, a ladder for 9, and the mini digger
    // for 1 (the Tools and Customer are set up just above this snippet).
    std::cout << v3::statement(kim);
    // All three versions are kept, in namespaces v1, v2 and v3, so they
    // can be compared: `same` is true only if all three strings are equal.
    const bool same = v1::statement(kim) == v3::statement(kim) &&
                      v2::statement(kim) == v3::statement(kim);
    std::cout << "all three versions agree: " << (same ? "yes" : "no") << '\n';

    // The new feature. A 7-day drill hire is charged as 5 days, plus the
    // power-tool deposit; a 1-day ladder hire has no deposit.
    std::cout << "quotes:\n";
    std::cout << "  " << v3::quote(drill, 7) << '\n';
    std::cout << "  " << v3::quote(ladder, 1) << '\n';
    // [/snippet:usage]
}
