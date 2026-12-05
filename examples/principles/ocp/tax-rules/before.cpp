#include "before.hpp"

namespace before {

std::string_view region_name(Region region) {
    switch (region) {
        case Region::north: return "north";
        case Region::south: return "south";
    }
    return "unknown";
}

// [snippet:before-impl]
// FLAWED as the shop grows. For each line: work out its amount, then jump
// to the code for this region and add that line's tax to the total. Every
// region's rules and rates sit inside the same loop, so adding a region
// means editing (and re-testing) the function north and south rely on.
long long tax_cents(const std::vector<Line>& basket, Region region) {
    long long total = 0;  // running total, in cents
    for (const Line& line : basket) {
        const long long amount = amount_cents(line);  // price x quantity
        // `switch` runs the `case` that matches `region`. `break` leaves
        // the switch; without it, execution would fall into the next case.
        switch (region) {
            case Region::north:  // food and books are zero-rated
                if (line.category == Category::food ||
                    line.category == Category::books) {
                    // This `break` leaves the switch (not just the if), so
                    // nothing is added for this line.
                    break;
                }
                total += tax_at(amount, 2000);  // 2000 basis points = 20 %
                break;
            case Region::south:  // a reduced rate for food and books
                if (line.category == Category::food ||
                    line.category == Category::books) {
                    total += tax_at(amount, 500);   // 5 %
                } else {
                    total += tax_at(amount, 1000);  // 10 %
                }
                break;
        }
    }
    return total;
}
// [/snippet:before-impl]

}  // namespace before
