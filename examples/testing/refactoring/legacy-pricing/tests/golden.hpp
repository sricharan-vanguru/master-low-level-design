#pragma once

// A golden-master test: run a version over a grid of inputs, one line of
// text per input, and compare every line with a file recorded from the
// code before it was changed.

#include <string>
#include <vector>

namespace pricing_testing {

// The signature every version keeps, with every input passed in.
using QuoteFunction = double (*)(int zone, double kg, int service, bool fragile, bool member,
                                 int pickup_weekday, double fuel_surcharge_percent);

// One line per input, for a grid chosen to reach every rule, every edge
// between rules, and the odd inputs the code accepts.
std::vector<std::string> quote_lines(QuoteFunction quote);

// The lines of a recorded file.
std::vector<std::string> read_lines(const std::string& path);

}  // namespace pricing_testing
