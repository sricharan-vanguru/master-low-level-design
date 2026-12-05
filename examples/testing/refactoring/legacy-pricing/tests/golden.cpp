#include "golden.hpp"

#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace pricing_testing {

// [snippet:grid]
// Runs one version of the price function over every combination of the
// values below, and returns one line of text per combination, always in
// the same order.
//
// The argument `quote` is a function pointer (the QuoteFunction type in
// golden.hpp): it names which version to run, such as v1::quote or
// v4::quote, so the same grid can be run against every step. Each line
// holds the inputs as well as the price, so when two runs disagree, the
// differing line says which parcel changed.
std::vector<std::string> quote_lines(QuoteFunction quote) {
    // The values to try for each input. Each is there to reach a rule or
    // an edge between rules; the page explains the choice of each.
    const int zones[] = {0, 1, 2, 3, 4, 5};                    // 0 and 5 do not exist
    // A NaN, "not a number": a double that is not equal to anything, itself
    // included, and makes every ordered comparison such as < or > false.
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    const double weights[] = {0, 0.5, 1, 1.01, 7.5, 30, 30.01,  // edges of the kg rules
                              not_a_number};                    // as std::stod("nan") gives
    // The service is passed as its number, 0, 1, or 2; this array gives the
    // name to print for each number: services[1] is "express".
    const char* const services[] = {"standard", "express", "overnight"};
    const int days[] = {1, 6, 0};  // Monday, Saturday, Sunday
    // The name to print for a day number, so day_names[6] is "Sat". Only
    // days 0, 1, and 6 are used, so the other slots are left empty.
    const char* const day_names[] = {"Sun", "Mon", "", "", "", "", "Sat"};
    const double fuel_surcharges[] = {0, 12.5};

    // Seven nested loops, one per input, so every combination is visited:
    // 6 zones x 8 weights x 3 services x 2 x 2 x 3 days x 2 = 3,456 lines.
    // The innermost loop changes fastest, so lines come in pairs that differ
    // only in the fuel surcharge. {false, true} is a list written in place for
    // the loop to walk through, so each flag is tried both ways.
    std::vector<std::string> lines;
    for (const int zone : zones) {
        for (const double kg : weights) {
            for (int service = 0; service < 3; ++service) {
                for (const bool fragile : {false, true}) {
                    for (const bool member : {false, true}) {
                        for (const int day : days) {
                            for (const double fuel : fuel_surcharges) {
                                // Build one line, such as
                                // "zone 2, 7.50 kg, express, fragile, member, Sat,
                                // fuel 12.5%: 25.87", in a fixed-size buffer.
                                // std::snprintf fills in each % placeholder in
                                // turn from the arguments after the format:
                                // %d a whole number, %.2f a number with two
                                // decimals, %s a piece of text, %% a plain %
                                // sign. It never writes more than `sizeof line`
                                // bytes, so a line too long is cut short rather
                                // than overflowing; real lines are about 70
                                // characters. The ?: picks ", fragile" or
                                // nothing. The price comes from calling the
                                // version under test, so a -1 refusal prints
                                // "-1.00". A NaN weight prints as this C
                                // library spells it, "nan".
                                char line[160];
                                std::snprintf(line, sizeof line,
                                              "zone %d, %.2f kg, %s%s%s, %s, fuel %.1f%%: %.2f",
                                              zone, kg, services[service],
                                              fragile ? ", fragile" : "",
                                              member ? ", member" : "", day_names[day], fuel,
                                              quote(zone, kg, service, fragile, member, day, fuel));
                                // Copy the text into a new std::string at the end
                                // of the vector; the buffer itself ends with this
                                // pass of the loop.
                                lines.emplace_back(line);
                            }
                        }
                    }
                }
            }
        }
    }
    return lines;
}
// [/snippet:grid]

std::vector<std::string> read_lines(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot read " + path);
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    return lines;
}

}  // namespace pricing_testing
